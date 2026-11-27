use std::sync::Arc;
use std::sync::atomic::{AtomicU32, AtomicU64, Ordering};
use std::time::Instant;

use cpal::traits::{DeviceTrait, HostTrait, StreamTrait};
use cpal::{BufferSize, ErrorKind, FrameCount, SampleFormat, SupportedBufferSize};

use crate::bridge::Session;

const MAXIMUM_FRAMES: usize = 8192;

pub fn requested_output_frames() -> Result<Option<u32>, String> {
    let Some(value) = std::env::var_os("PRODUCER_PROTOTYPE_OUTPUT_FRAMES") else {
        return Ok(None);
    };
    let frames = value
        .to_str()
        .and_then(|value| value.parse::<u32>().ok())
        .filter(|frames| (16..=MAXIMUM_FRAMES as u32).contains(frames))
        .ok_or("PRODUCER_PROTOTYPE_OUTPUT_FRAMES must be between 16 and 8192")?;
    Ok(Some(frames))
}

pub struct CpalOutput {
    _stream: cpal::Stream,
    stats: Arc<OutputCounters>,
    pub description: String,
}

#[derive(Default)]
struct OutputCounters {
    callbacks: AtomicU64,
    deadline_misses: AtomicU64,
    max_callback_us: AtomicU64,
    output_stream_latency_frames: AtomicU32,
    xruns: AtomicU32,
    disconnects: AtomicU32,
    invalidations: AtomicU32,
    errors: AtomicU32,
}

impl CpalOutput {
    pub fn open(
        session: &mut Session,
        selected_device: Option<&str>,
        nominal_frames: FrameCount,
    ) -> Result<Self, String> {
        let host = cpal::default_host();
        let device = if let Some(name) = selected_device {
            host.output_devices()
                .map_err(|error| error.to_string())?
                .find(|device| {
                    device
                        .description()
                        .is_ok_and(|description| description.name() == name)
                })
        } else {
            host.default_output_device()
        }
        .ok_or("CPAL output device is unavailable")?;
        let name = device
            .description()
            .map_err(|error| error.to_string())?
            .name()
            .to_owned();
        let ranges = device
            .supported_output_configs()
            .map_err(|error| error.to_string())?;
        let range = ranges
            .filter(|range| range.sample_format() == SampleFormat::F32 && range.channels() == 2)
            .find(|range| range.min_sample_rate() <= 48_000 && 48_000 <= range.max_sample_rate())
            .ok_or("CPAL device does not expose a stereo f32 stream at 48 kHz")?;
        let buffer_size = match range.buffer_size() {
            SupportedBufferSize::Range { min, max } if (*min..=*max).contains(&nominal_frames) => {
                BufferSize::Fixed(nominal_frames)
            }
            _ => BufferSize::Default,
        };
        let mut config = range.with_sample_rate(48_000).config();
        config.buffer_size = buffer_size;
        let mut renderer =
            session.open_external_output(config.sample_rate, MAXIMUM_FRAMES as i32, &name)?;
        let stats = Arc::new(OutputCounters::default());
        let stream_stats = stats.clone();
        let callback_stats = stats.clone();
        let rate = f64::from(config.sample_rate);
        let channels = usize::from(config.channels);
        #[cfg(target_os = "macos")]
        let follows_system_default = selected_device.is_none();
        let mut left = vec![0.0; MAXIMUM_FRAMES];
        let mut right = vec![0.0; MAXIMUM_FRAMES];
        let stream = device.build_output_stream(
            config,
            move |output: &mut [f32], info| {
                let entered = Instant::now();
                let timestamp = info.timestamp();
                let stream_latency = callback_stats
                    .output_stream_latency_frames
                    .load(Ordering::Relaxed);
                let lead = timestamp
                    .playback
                    .checked_duration_since(timestamp.callback)
                    .unwrap_or_default()
                    .as_secs_f64()
                    + f64::from(stream_latency) / rate;
                let mut offset = 0;
                for block in output.chunks_mut(MAXIMUM_FRAMES * channels) {
                    let frames = block.len() / channels;
                    let rendered_left = &mut left[..frames];
                    let rendered_right = &mut right[..frames];
                    let playback_lead =
                        lead + offset as f64 / rate - entered.elapsed().as_secs_f64();
                    renderer.render(rendered_left, rendered_right, playback_lead);
                    for (frame, (&l, &r)) in block
                        .chunks_exact_mut(channels)
                        .zip(rendered_left.iter().zip(rendered_right.iter()))
                    {
                        frame[0] = l;
                        frame[1] = r;
                    }
                    offset += frames;
                }
                let elapsed = entered.elapsed();
                callback_stats.callbacks.fetch_add(1, Ordering::Relaxed);
                callback_stats
                    .max_callback_us
                    .fetch_max(elapsed.as_micros() as u64, Ordering::Relaxed);
                if elapsed.as_secs_f64() > offset as f64 / rate {
                    callback_stats
                        .deadline_misses
                        .fetch_add(1, Ordering::Relaxed);
                }
            },
            move |error| {
                let counter = match error.kind() {
                    ErrorKind::DeviceChanged => {
                        #[cfg(target_os = "macos")]
                        if follows_system_default {
                            stream_stats.output_stream_latency_frames.store(
                                crate::bridge::output_stream_latency(None),
                                Ordering::Relaxed,
                            );
                        }
                        return;
                    }
                    ErrorKind::RealtimeDenied => return,
                    ErrorKind::Xrun => &stream_stats.xruns,
                    ErrorKind::DeviceNotAvailable => &stream_stats.disconnects,
                    ErrorKind::StreamInvalidated => &stream_stats.invalidations,
                    _ => &stream_stats.errors,
                };
                counter.fetch_add(1, Ordering::Relaxed);
            },
            None,
        );
        let stream = match stream {
            Ok(stream) => stream,
            Err(error) => {
                session.close_external_output();
                return Err(error.to_string());
            }
        };
        #[cfg(target_os = "macos")]
        {
            // CPAL's Core Audio timestamp estimate includes the device buffer, latency and safety
            // offset. Add the output stream latency separately, as JUCE does.
            let frames = if follows_system_default {
                crate::bridge::output_stream_latency(None)
            } else {
                device
                    .id()
                    .map_or(0, |id| crate::bridge::output_stream_latency(Some(id.id())))
            };
            stats
                .output_stream_latency_frames
                .store(frames, Ordering::Relaxed);
        }
        if let Err(error) = stream.play() {
            drop(stream);
            session.close_external_output();
            return Err(error.to_string());
        }

        let description = format!(
            "{name} · {} Hz · {} channels · f32 · {:?}",
            config.sample_rate, config.channels, config.buffer_size
        );
        Ok(Self {
            _stream: stream,
            stats,
            description,
        })
    }

    pub fn errors(&self) -> u32 {
        self.stats.disconnects.load(Ordering::Relaxed)
            + self.stats.invalidations.load(Ordering::Relaxed)
            + self.stats.errors.load(Ordering::Relaxed)
    }

    pub fn fault(&self) -> Option<&'static str> {
        if self.stats.disconnects.load(Ordering::Relaxed) > 0 {
            Some("CPAL output disconnected")
        } else if self.stats.invalidations.load(Ordering::Relaxed) > 0 {
            Some("CPAL output configuration changed")
        } else if self.stats.errors.load(Ordering::Relaxed) > 0 {
            Some("CPAL output stream failed")
        } else {
            None
        }
    }

    pub fn metrics(&self) -> String {
        format!(
            "callbacks={}, max_callback_us={}, deadline_misses={}, xruns={}, disconnects={}, invalidations={}, other_errors={}, output_stream_latency_frames={}",
            self.stats.callbacks.load(Ordering::Relaxed),
            self.stats.max_callback_us.load(Ordering::Relaxed),
            self.stats.deadline_misses.load(Ordering::Relaxed),
            self.stats.xruns.load(Ordering::Relaxed),
            self.stats.disconnects.load(Ordering::Relaxed),
            self.stats.invalidations.load(Ordering::Relaxed),
            self.stats.errors.load(Ordering::Relaxed),
            self.stats
                .output_stream_latency_frames
                .load(Ordering::Relaxed),
        )
    }
}

pub fn output_devices() -> Result<Vec<String>, String> {
    let host = cpal::default_host();
    Ok(host
        .output_devices()
        .map_err(|error| error.to_string())?
        .filter_map(|device| device.description().ok().map(|item| item.name().to_owned()))
        .collect())
}

pub fn input_devices() -> Result<Vec<String>, String> {
    let host = cpal::default_host();
    Ok(host
        .input_devices()
        .map_err(|error| error.to_string())?
        .filter_map(|device| device.description().ok().map(|item| item.name().to_owned()))
        .collect())
}

pub fn input_probe(duration: std::time::Duration) -> Result<String, String> {
    use std::sync::atomic::AtomicU64;

    #[cfg(target_os = "macos")]
    crate::bridge::request_microphone_access()?;
    let host = cpal::default_host();
    let device = host
        .default_input_device()
        .ok_or("CPAL input device is unavailable")?;
    let name = device
        .description()
        .map_err(|error| error.to_string())?
        .name()
        .to_owned();
    let format = device
        .default_input_config()
        .map_err(|error| error.to_string())?;
    if format.sample_format() != SampleFormat::F32 {
        return Err(format!(
            "{name} does not offer f32 as its default input format"
        ));
    }
    let config = format.config();
    let channels = u64::from(config.channels);
    let callbacks = Arc::new(AtomicU64::new(0));
    let frames = Arc::new(AtomicU64::new(0));
    let errors = Arc::new(AtomicU32::new(0));
    let peak = Arc::new(AtomicU32::new(0));
    let received_callbacks = callbacks.clone();
    let received_frames = frames.clone();
    let stream_errors = errors.clone();
    let received_peak = peak.clone();
    let stream = device
        .build_input_stream(
            config,
            move |input: &[f32], _| {
                received_callbacks.fetch_add(1, Ordering::Relaxed);
                received_frames.fetch_add(input.len() as u64 / channels, Ordering::Relaxed);
                let maximum = input
                    .iter()
                    .filter(|sample| sample.is_finite())
                    .fold(0.0_f32, |maximum, sample| maximum.max(sample.abs()));
                received_peak.fetch_max(maximum.to_bits(), Ordering::Relaxed);
            },
            move |_| {
                stream_errors.fetch_add(1, Ordering::Relaxed);
            },
            None,
        )
        .map_err(|error| error.to_string())?;
    stream.play().map_err(|error| error.to_string())?;
    std::thread::sleep(duration);
    drop(stream);
    let frames = frames.load(Ordering::Relaxed);
    let callbacks = callbacks.load(Ordering::Relaxed);
    let errors = errors.load(Ordering::Relaxed);
    if frames == 0 || errors != 0 {
        return Err(format!(
            "{name}: {callbacks} input callbacks, {frames} frames, {errors} errors"
        ));
    }
    Ok(format!(
        "{name} · {} Hz · {channels} channels · {callbacks} input callbacks · {frames} frames · peak {:.6}",
        config.sample_rate,
        f32::from_bits(peak.load(Ordering::Relaxed))
    ))
}
