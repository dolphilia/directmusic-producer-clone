use super::*;

#[derive(Clone, Copy)]
#[repr(C)]
struct NativePathBuffer {
    index: u64,
    port: u64,
    name: *const c_char,
    channels: u32,
    flags: u32,
    volume: i32,
    pan: i32,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct PathRoute {
    pub port: u64,
    pub route: u64,
    pub base: u32,
    pub count: u32,
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativePathEffect {
    index: u64,
    target: u64,
    name: *const c_char,
    attenuation: i32,
    kind: u8,
}

#[derive(Clone)]
pub struct PathBuffer {
    pub index: u64,
    pub port: u64,
    pub name: String,
    pub channels: u32,
    pub mix_in: bool,
    pub volume: i32,
    pub pan: i32,
    pub buses: Vec<u32>,
    pub effects: Vec<PathEffect>,
}

#[derive(Clone)]
pub struct PathEffect {
    pub index: u64,
    pub target: u64,
    pub name: String,
    pub attenuation: i32,
    pub kind: u8,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u32)]
pub enum PathOperation {
    AddBuffer,
    RemoveBuffer,
    Levels,
    Buses,
    AddPort,
    PortRange,
    Route,
    RemoveRoute,
    Effect,
    EffectName,
    MoveEffect,
    RemoveEffect,
    Send,
    SetSend,
}

pub struct PathChange<'a> {
    pub operation: PathOperation,
    pub index: u64,
    pub item: u64,
    pub target: u64,
    pub values: [i32; 2],
    pub name: &'a str,
    pub indices: &'a [u32],
}

impl PathChange<'_> {
    pub fn new(operation: PathOperation) -> Self {
        Self {
            operation,
            index: u64::MAX,
            item: u64::MAX,
            target: u64::MAX,
            values: [0; 2],
            name: "",
            indices: &[],
        }
    }
}

#[repr(C)]
struct NativePathChange {
    index: u64,
    item: u64,
    target: u64,
    values: [i32; 2],
    operation: PathOperation,
    name: *const c_char,
    indices: *const u32,
    count: usize,
}

unsafe extern "C" {
    fn prototype_audio_path_buffers(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        out: *mut NativePathBuffer,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_audio_path_routes(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        out: *mut PathRoute,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_audio_path_effects(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        index: u64,
        out: *mut NativePathEffect,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_audio_path_indices(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        buffer: u64,
        port: u64,
        route: u64,
        out: *mut u32,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_audio_path_edit(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        change: NativePathChange,
    ) -> bool;
}

impl Session {
    pub fn audio_path_buffers(&self, address: ExtensionAddress) -> Result<Vec<PathBuffer>, String> {
        let raw = self.style_rows(|out, cap, count| unsafe {
            prototype_audio_path_buffers(self.0.as_ptr(), address, out, cap, count)
        })?;
        let buffers = raw
            .into_iter()
            .map(|row| {
                Ok(PathBuffer {
                    index: row.index,
                    port: row.port,
                    name: self.copy_string(row.name)?,
                    channels: row.channels,
                    mix_in: row.flags & 8 != 0,
                    volume: row.volume,
                    pan: row.pan,
                    buses: Vec::new(),
                    effects: Vec::new(),
                })
            })
            .collect::<Result<Vec<_>, String>>()?;
        buffers
            .into_iter()
            .map(|mut row| {
                row.buses = self.audio_path_indices(address, row.index, 0, 0)?;
                row.effects = self
                    .style_rows(|out, cap, count| unsafe {
                        prototype_audio_path_effects(
                            self.0.as_ptr(),
                            address,
                            row.index,
                            out,
                            cap,
                            count,
                        )
                    })?
                    .into_iter()
                    .map(|effect| {
                        Ok(PathEffect {
                            index: effect.index,
                            target: effect.target,
                            name: self.copy_string(effect.name)?,
                            attenuation: effect.attenuation,
                            kind: effect.kind,
                        })
                    })
                    .collect::<Result<_, String>>()?;
                Ok(row)
            })
            .collect()
    }

    pub fn audio_path_routes(
        &self,
        address: ExtensionAddress,
    ) -> Result<Vec<(PathRoute, Vec<u32>)>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_audio_path_routes(self.0.as_ptr(), address, out, cap, count)
        })?
        .into_iter()
        .map(|row| {
            let buffers = if row.route == u64::MAX {
                Vec::new()
            } else {
                self.audio_path_indices(address, u64::MAX, row.port, row.route)?
            };
            Ok((row, buffers))
        })
        .collect()
    }

    fn audio_path_indices(
        &self,
        address: ExtensionAddress,
        buffer: u64,
        port: u64,
        route: u64,
    ) -> Result<Vec<u32>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_audio_path_indices(
                self.0.as_ptr(),
                address,
                buffer,
                port,
                route,
                out,
                cap,
                count,
            )
        })
    }

    pub fn edit_audio_path(
        &mut self,
        address: ExtensionAddress,
        change: PathChange<'_>,
    ) -> Result<(), String> {
        let name = CString::new(change.name).map_err(|_| "Effect name contains NUL")?;
        let value = NativePathChange {
            index: change.index,
            item: change.item,
            target: change.target,
            values: change.values,
            operation: change.operation,
            name: name.as_ptr(),
            indices: change.indices.as_ptr(),
            count: change.indices.len(),
        };
        self.check(unsafe { prototype_audio_path_edit(self.0.as_ptr(), address, value) })
    }
}
