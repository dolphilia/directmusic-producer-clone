use std::num::NonZeroU32;
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, Ordering};

use parley::layout::PositionedLayoutItem;
use skrifa::outline::{DrawSettings, OutlinePen};
use skrifa::{FontRef, GlyphId, MetadataProvider, instance::Size};
use vello_gpu::kurbo::{Affine, BezPath, PathEl, Rect, Shape};
use winit::{dpi::PhysicalSize, window::Window};

pub type Rgb = [u8; 3];

pub enum Mark {
    Rect(Rect, Rgb),
    Path(BezPath, Rgb),
    PushClip(Rect),
    PopClip,
}

pub fn text(marks: &mut Vec<Mark>, layout: &parley::Layout<()>, x: f64, y: f64, color: Rgb) {
    draw_text(marks, layout, x, y, color, usize::MAX, None, None);
}

pub fn text_first_line(
    marks: &mut Vec<Mark>,
    layout: &parley::Layout<()>,
    x: f64,
    y: f64,
    color: Rgb,
    right: Option<f64>,
) {
    draw_text(marks, layout, x, y, color, 1, right, None);
}

pub fn text_in_viewport(
    marks: &mut Vec<Mark>,
    layout: &parley::Layout<()>,
    x: f64,
    y: f64,
    color: Rgb,
    viewport: Rect,
) {
    draw_text(marks, layout, x, y, color, usize::MAX, None, Some(viewport));
}

fn draw_text(
    marks: &mut Vec<Mark>,
    layout: &parley::Layout<()>,
    x: f64,
    y: f64,
    color: Rgb,
    lines: usize,
    right: Option<f64>,
    viewport: Option<Rect>,
) {
    for line in layout.lines().take(lines) {
        if let Some(viewport) = viewport {
            let metrics = line.metrics();
            if y + f64::from(metrics.block_min_coord.min(metrics.content_block_min_coord))
                >= viewport.y1
            {
                break;
            }
            if y + f64::from(metrics.block_max_coord.max(metrics.content_block_max_coord))
                <= viewport.y0
            {
                continue;
            }
        }
        for item in line.items() {
            let PositionedLayoutItem::GlyphRun(glyphs) = item else {
                continue;
            };
            let run = glyphs.run();
            let font_data = run.font();
            let Ok(font) = FontRef::from_index(font_data.data.as_ref(), font_data.index) else {
                continue;
            };
            let outlines = font.outline_glyphs();
            let coords = run
                .normalized_coords()
                .iter()
                .map(|coord| skrifa::instance::NormalizedCoord::from_bits(coord.to_bits()))
                .collect::<Vec<_>>();
            for glyph in glyphs.positioned_glyphs() {
                let Some(outline) = outlines.get(GlyphId::new(u32::from(glyph.id))) else {
                    continue;
                };
                let mut pen = GlyphOutline {
                    x: x + f64::from(glyph.x),
                    y: y + f64::from(glyph.y),
                    path: BezPath::new(),
                };
                let settings =
                    DrawSettings::unhinted(Size::new(run.font_size()), coords.as_slice());
                if outline.draw(settings, &mut pen).is_ok()
                    && !pen.path.is_empty()
                    && right.is_none_or(|right| pen.path.bounding_box().x1 <= right)
                {
                    marks.push(Mark::Path(pen.path, color));
                }
            }
        }
    }
}

struct GlyphOutline {
    x: f64,
    y: f64,
    path: BezPath,
}

impl GlyphOutline {
    fn point(&self, x: f32, y: f32) -> (f64, f64) {
        (self.x + f64::from(x), self.y - f64::from(y))
    }
}

impl OutlinePen for GlyphOutline {
    fn move_to(&mut self, x: f32, y: f32) {
        self.path.move_to(self.point(x, y));
    }
    fn line_to(&mut self, x: f32, y: f32) {
        self.path.line_to(self.point(x, y));
    }
    fn quad_to(&mut self, x: f32, y: f32, x1: f32, y1: f32) {
        self.path.quad_to(self.point(x, y), self.point(x1, y1));
    }
    fn curve_to(&mut self, x: f32, y: f32, x1: f32, y1: f32, x2: f32, y2: f32) {
        self.path
            .curve_to(self.point(x, y), self.point(x1, y1), self.point(x2, y2));
    }
    fn close(&mut self) {
        self.path.close_path();
    }
}

pub enum Drawing {
    Gpu(Box<Gpu>),
    Cpu(Cpu),
}

impl Drawing {
    pub fn new(window: Arc<Window>, force_cpu: bool) -> Result<(Self, Option<String>), String> {
        if force_cpu {
            return Ok((Self::cpu(window)?, None));
        }
        match pollster::block_on(Gpu::new(window.clone())) {
            Ok(gpu) => Ok((Self::Gpu(Box::new(gpu)), None)),
            Err(error) => Ok((Self::cpu(window)?, Some(error))),
        }
    }

    pub fn cpu(window: Arc<Window>) -> Result<Self, String> {
        let context =
            softbuffer::Context::new(window.clone()).map_err(|error| error.to_string())?;
        let surface =
            softbuffer::Surface::new(&context, window).map_err(|error| error.to_string())?;
        Ok(Self::Cpu(Cpu {
            surface,
            pixels: None,
        }))
    }

    pub fn label(&self) -> &'static str {
        match self {
            Self::Gpu(_) => "GPU",
            Self::Cpu(_) => "CPU",
        }
    }

    pub fn draw(
        &mut self,
        size: PhysicalSize<u32>,
        scale: f64,
        marks: &[Mark],
    ) -> Result<(), String> {
        if size.width == 0 || size.height == 0 {
            return Ok(());
        }
        match self {
            Self::Gpu(gpu) => gpu.draw(size, scale, marks),
            Self::Cpu(cpu) => cpu.draw(size, scale, marks),
        }
    }
}

pub struct Gpu {
    surface: wgpu::Surface<'static>,
    config: wgpu::SurfaceConfiguration,
    device: wgpu::Device,
    queue: wgpu::Queue,
    renderer: vello_gpu::Renderer,
    resources: vello_gpu::Resources,
    scene: vello_gpu::Scene,
    lost: Arc<AtomicBool>,
}

impl Gpu {
    async fn new(window: Arc<Window>) -> Result<Self, String> {
        let size = window.inner_size();
        let descriptor = wgpu::InstanceDescriptor::new_without_display_handle_from_env();
        if !descriptor
            .backends
            .intersects(wgpu::Instance::enabled_backend_features())
        {
            return Err("No compatible GPU backend is enabled".into());
        }
        let instance = wgpu::Instance::new(descriptor);
        let surface = instance
            .create_surface(window)
            .map_err(|error| error.to_string())?;
        let adapter = instance
            .request_adapter(&wgpu::RequestAdapterOptions {
                compatible_surface: Some(&surface),
                ..Default::default()
            })
            .await
            .map_err(|error| error.to_string())?;
        let (device, queue) = adapter
            .request_device(&wgpu::DeviceDescriptor::default())
            .await
            .map_err(|error| error.to_string())?;
        let mut config = surface
            .get_default_config(&adapter, size.width.max(1), size.height.max(1))
            .ok_or("GPU does not support this window")?;
        let formats = surface.get_capabilities(&adapter).formats;
        if let Some(format) = formats.iter().find(|format| !format.is_srgb()) {
            config.format = *format;
        }
        surface.configure(&device, &config);
        let width = u16::try_from(config.width).map_err(|_| "Window is too wide for Vello")?;
        let height = u16::try_from(config.height).map_err(|_| "Window is too tall for Vello")?;
        let (renderer, resources) = vello_gpu::Renderer::new(
            &device,
            &queue,
            &vello_gpu::RenderTargetConfig {
                format: config.format,
                width,
                height,
            },
        );
        let lost = Arc::new(AtomicBool::new(false));
        let callback_state = lost.clone();
        device.set_device_lost_callback(move |_, _| callback_state.store(true, Ordering::Relaxed));
        Ok(Self {
            surface,
            config,
            device,
            queue,
            renderer,
            resources,
            scene: vello_gpu::Scene::new(width, height),
            lost,
        })
    }

    fn draw(&mut self, size: PhysicalSize<u32>, scale: f64, marks: &[Mark]) -> Result<(), String> {
        if self.lost.load(Ordering::Relaxed) {
            return Err("GPU device was lost".into());
        }
        let width = u16::try_from(size.width).map_err(|_| "Window is too wide for Vello")?;
        let height = u16::try_from(size.height).map_err(|_| "Window is too tall for Vello")?;
        if size.width != self.config.width || size.height != self.config.height {
            self.config.width = size.width;
            self.config.height = size.height;
            self.surface.configure(&self.device, &self.config);
        }

        let target = match self.surface.get_current_texture() {
            wgpu::CurrentSurfaceTexture::Success(target)
            | wgpu::CurrentSurfaceTexture::Suboptimal(target) => target,
            wgpu::CurrentSurfaceTexture::Outdated => {
                self.surface.configure(&self.device, &self.config);
                match self.surface.get_current_texture() {
                    wgpu::CurrentSurfaceTexture::Success(target)
                    | wgpu::CurrentSurfaceTexture::Suboptimal(target) => target,
                    _ => return Err("GPU surface could not be reconfigured".into()),
                }
            }
            wgpu::CurrentSurfaceTexture::Occluded | wgpu::CurrentSurfaceTexture::Timeout => {
                return Ok(());
            }
            _ => return Err("GPU surface unavailable".into()),
        };

        self.scene.reset_and_resize(width, height);
        self.scene.set_transform(Affine::scale(scale));
        for mark in marks {
            let color = match mark {
                Mark::Rect(_, color) | Mark::Path(_, color) => color,
                Mark::PushClip(rect) => {
                    self.scene.push_clip_rect(rect);
                    continue;
                }
                Mark::PopClip => {
                    self.scene.pop_clip();
                    continue;
                }
            };
            self.scene.set_paint(vello_gpu::peniko::Color::from_rgb8(
                color[0], color[1], color[2],
            ));
            match mark {
                Mark::Rect(rect, _) => self.scene.fill_rect(rect),
                Mark::Path(path, _) => self.scene.fill_path(path),
                Mark::PushClip(_) | Mark::PopClip => unreachable!(),
            }
        }
        let view = target
            .texture
            .create_view(&wgpu::TextureViewDescriptor::default());
        let mut encoder = self
            .device
            .create_command_encoder(&wgpu::CommandEncoderDescriptor::default());
        self.renderer
            .render(
                &self.scene,
                &mut self.resources,
                &mut encoder,
                vello_gpu::RenderTarget {
                    view: &view,
                    depth_view: None,
                },
                &vello_gpu::TextureBindings::new(),
                vello_gpu::RenderOptions::default(),
            )
            .map_err(|error| format!("{error:?}"))?;
        self.queue.submit([encoder.finish()]);
        self.queue.present(target);
        Ok(())
    }
}

pub struct Cpu {
    surface: softbuffer::Surface<Arc<Window>, Arc<Window>>,
    pixels: Option<tiny_skia::Pixmap>,
}

impl Cpu {
    fn draw(&mut self, size: PhysicalSize<u32>, scale: f64, marks: &[Mark]) -> Result<(), String> {
        if !self
            .pixels
            .as_ref()
            .is_some_and(|p| p.width() == size.width && p.height() == size.height)
        {
            self.surface
                .resize(
                    NonZeroU32::new(size.width).unwrap(),
                    NonZeroU32::new(size.height).unwrap(),
                )
                .map_err(|error| error.to_string())?;
            self.pixels = tiny_skia::Pixmap::new(size.width, size.height);
        }
        let pixels = self
            .pixels
            .as_mut()
            .ok_or("Cannot allocate the CPU image")?;
        let transform = tiny_skia::Transform::from_scale(scale as f32, scale as f32);
        let mut paint = tiny_skia::Paint::default();
        let mut clips: Vec<(Rect, tiny_skia::Mask)> = Vec::new();
        for mark in marks {
            let color = match mark {
                Mark::Rect(_, color) | Mark::Path(_, color) => color,
                Mark::PushClip(rect) => {
                    let clip = clips
                        .last()
                        .map_or(*rect, |(parent, _)| parent.intersect(*rect));
                    let mut mask = tiny_skia::Mask::new(size.width, size.height)
                        .ok_or("Cannot allocate the CPU clip mask")?;
                    if let Some(rect) = tiny_skia::Rect::from_ltrb(
                        clip.x0 as f32,
                        clip.y0 as f32,
                        clip.x1 as f32,
                        clip.y1 as f32,
                    ) {
                        let path = tiny_skia::PathBuilder::from_rect(rect);
                        mask.fill_path(&path, tiny_skia::FillRule::Winding, false, transform);
                    }
                    clips.push((clip, mask));
                    continue;
                }
                Mark::PopClip => {
                    clips.pop();
                    continue;
                }
            };
            paint.set_color_rgba8(color[0], color[1], color[2], 255);
            let mask = clips.last().map(|(_, mask)| mask);
            match mark {
                Mark::Rect(rect, _) => {
                    if let Some(rect) = tiny_skia::Rect::from_ltrb(
                        rect.x0 as f32,
                        rect.y0 as f32,
                        rect.x1 as f32,
                        rect.y1 as f32,
                    ) {
                        pixels.fill_rect(rect, &paint, transform, mask);
                    }
                }
                Mark::Path(path, _) => {
                    let mut builder = tiny_skia::PathBuilder::new();
                    for el in path.elements() {
                        match el {
                            PathEl::MoveTo(p) => builder.move_to(p.x as f32, p.y as f32),
                            PathEl::LineTo(p) => builder.line_to(p.x as f32, p.y as f32),
                            PathEl::QuadTo(p, q) => {
                                builder.quad_to(p.x as f32, p.y as f32, q.x as f32, q.y as f32)
                            }
                            PathEl::CurveTo(p, q, r) => builder.cubic_to(
                                p.x as f32, p.y as f32, q.x as f32, q.y as f32, r.x as f32,
                                r.y as f32,
                            ),
                            PathEl::ClosePath => builder.close(),
                        }
                    }
                    if let Some(path) = builder.finish() {
                        pixels.fill_path(
                            &path,
                            &paint,
                            tiny_skia::FillRule::Winding,
                            transform,
                            mask,
                        );
                    }
                }
                Mark::PushClip(_) | Mark::PopClip => unreachable!(),
            }
        }
        let mut buffer = self
            .surface
            .buffer_mut()
            .map_err(|error| error.to_string())?;
        let output = &mut *buffer;
        for (dest, src) in output.iter_mut().zip(pixels.data().chunks_exact(4)) {
            *dest = u32::from_be_bytes([0, src[0], src[1], src[2]]);
        }
        buffer.present().map_err(|error| error.to_string())
    }
}
