use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum ExtensionKind {
    AudioPath = 7,
    Container = 9,
    ToolGraph = 10,
}

impl ExtensionKind {
    pub fn label(self) -> &'static str {
        match self {
            Self::AudioPath => "AudioPath",
            Self::Container => "Container",
            Self::ToolGraph => "ToolGraph",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct ExtensionAddress {
    pub document: DocumentId,
    pub scope: u8,
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeContainerEntry {
    index: u64,
    source: DocumentId,
    name: *const c_char,
    alias: *const c_char,
    filename: *const c_char,
    kind: u8,
    reference: bool,
    embedded: bool,
    keep: bool,
}

#[derive(Clone)]
pub struct ContainerEntry {
    pub index: u64,
    pub source: DocumentId,
    pub name: String,
    pub alias: String,
    pub filename: String,
    pub kind: DocumentKind,
    pub reference: bool,
    pub embedded: bool,
    pub keep: bool,
}

pub enum ContainerEdit {
    Add {
        source: DocumentId,
        reference: bool,
    },
    Properties {
        index: u64,
        alias: String,
        keep: bool,
        reference: bool,
    },
    Remove(u64),
    Embed {
        index: u64,
        source: DocumentId,
    },
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeContainerChange {
    index: u64,
    source: DocumentId,
    alias: *const c_char,
    operation: u8,
    reference: bool,
    keep: bool,
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeTool {
    index: u64,
    name: *const c_char,
    gain: f32,
    velocity: bool,
    enabled: bool,
}

#[derive(Clone)]
pub struct GraphTool {
    pub index: u64,
    pub name: String,
    pub gain: Option<f32>,
    pub enabled: bool,
    pub channels: Vec<u32>,
}

unsafe extern "C" {
    fn prototype_extension_create(
        app: *mut NativePrototype,
        kind: ExtensionKind,
        name: *const c_char,
        id: *mut DocumentId,
    ) -> bool;
    fn prototype_extension_embed(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        kind: ExtensionKind,
        source: DocumentId,
    ) -> bool;
    fn prototype_extension_exists(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        kind: ExtensionKind,
    ) -> bool;
    fn prototype_export_runtime(
        app: *mut NativePrototype,
        id: DocumentId,
        path: *const c_char,
    ) -> bool;
    fn prototype_container_entries(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        items: *mut NativeContainerEntry,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_container_edit(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        changes: *const NativeContainerChange,
        count: usize,
    ) -> bool;
    fn prototype_container_resolve(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        index: u64,
    ) -> bool;
    fn prototype_container_play(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        alias: *const c_char,
    ) -> bool;
    fn prototype_tool_graph(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        rows: *mut NativeTool,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_tool_channels(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        index: u64,
        group: u64,
        channels: *mut u32,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_tool_groups(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        group: u64,
        channels: *const u32,
        count: usize,
    ) -> bool;
    fn prototype_tool_assign(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        index: u64,
        channels: *const u32,
        count: usize,
        enabled: bool,
    ) -> bool;
    fn prototype_tool_add(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        channels: *const u32,
        count: usize,
    ) -> bool;
    fn prototype_tool_edit(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        index: u64,
        name: *const c_char,
        gain: *const f32,
    ) -> bool;
    fn prototype_tool_move(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        from: u64,
        to: u64,
    ) -> bool;
    fn prototype_tool_remove(
        app: *mut NativePrototype,
        address: ExtensionAddress,
        index: u64,
    ) -> bool;
}

impl Session {
    pub fn extension_create(
        &mut self,
        kind: ExtensionKind,
        name: &str,
    ) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "Document name contains NUL")?;
        let mut id = 0;
        self.check(unsafe {
            prototype_extension_create(self.0.as_ptr(), kind, name.as_ptr(), &mut id)
        })?;
        Ok(id)
    }

    pub fn extension_embed(
        &mut self,
        address: ExtensionAddress,
        kind: ExtensionKind,
        source: DocumentId,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_extension_embed(self.0.as_ptr(), address, kind, source) })
    }

    pub fn extension_exists(&self, address: ExtensionAddress, kind: ExtensionKind) -> bool {
        unsafe { prototype_extension_exists(self.0.as_ptr(), address, kind) }
    }

    pub fn export_runtime(&mut self, id: DocumentId, path: &Path) -> Result<(), String> {
        let path = path_argument(Some(path))?.ok_or("Choose a destination")?;
        self.check(unsafe { prototype_export_runtime(self.0.as_ptr(), id, path.as_ptr()) })
    }

    pub fn container_entries(
        &self,
        address: ExtensionAddress,
    ) -> Result<Vec<ContainerEntry>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_container_entries(self.0.as_ptr(), address, out, cap, count)
        })?
        .into_iter()
        .map(|row| {
            Ok(ContainerEntry {
                index: row.index,
                source: row.source,
                name: self.copy_string(row.name)?,
                alias: self.copy_string(row.alias)?,
                filename: self.copy_string(row.filename)?,
                kind: DocumentKind::from(row.kind),
                reference: row.reference,
                embedded: row.embedded,
                keep: row.keep,
            })
        })
        .collect()
    }

    pub fn container_edit(
        &mut self,
        address: ExtensionAddress,
        edits: &[ContainerEdit],
    ) -> Result<(), String> {
        let aliases: Vec<_> = edits
            .iter()
            .map(|edit| match edit {
                ContainerEdit::Properties { alias, .. } => CString::new(alias.as_str())
                    .map(Some)
                    .map_err(|_| "Alias contains NUL"),
                _ => Ok(None),
            })
            .collect::<Result<_, _>>()?;
        let rows: Vec<_> = edits
            .iter()
            .zip(&aliases)
            .map(|(edit, alias)| {
                let (index, source, operation, reference, keep) = match *edit {
                    ContainerEdit::Add { source, reference } => (0, source, 0, reference, false),
                    ContainerEdit::Properties {
                        index,
                        reference,
                        keep,
                        ..
                    } => (index, 0, 1, reference, keep),
                    ContainerEdit::Remove(index) => (index, 0, 2, false, false),
                    ContainerEdit::Embed { index, source } => (index, source, 3, false, false),
                };
                NativeContainerChange {
                    index,
                    source,
                    operation,
                    reference,
                    keep,
                    alias: alias
                        .as_ref()
                        .map_or(std::ptr::null(), |alias| alias.as_ptr()),
                }
            })
            .collect();
        self.check(unsafe {
            prototype_container_edit(self.0.as_ptr(), address, rows.as_ptr(), rows.len())
        })
    }

    pub fn container_resolve(
        &mut self,
        address: ExtensionAddress,
        index: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_container_resolve(self.0.as_ptr(), address, index) })
    }

    pub fn container_play(&mut self, address: ExtensionAddress, alias: &str) -> Result<(), String> {
        let alias = CString::new(alias).map_err(|_| "Alias contains NUL")?;
        self.check(unsafe { prototype_container_play(self.0.as_ptr(), address, alias.as_ptr()) })
    }

    pub fn graph_tools(&self, address: ExtensionAddress) -> Result<Vec<GraphTool>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_tool_graph(self.0.as_ptr(), address, out, cap, count)
        })?
        .into_iter()
        .map(|row| {
            Ok(GraphTool {
                index: row.index,
                name: self.copy_string(row.name)?,
                gain: row.velocity.then_some(row.gain),
                enabled: row.enabled,
                channels: self.tool_channels(address, row.index, u64::MAX)?,
            })
        })
        .collect()
    }

    fn tool_channels(
        &self,
        address: ExtensionAddress,
        index: u64,
        group: u64,
    ) -> Result<Vec<u32>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_tool_channels(self.0.as_ptr(), address, index, group, out, cap, count)
        })
    }

    pub fn tool_groups(&self, address: ExtensionAddress) -> Result<Vec<Vec<u32>>, String> {
        let mut count = 0;
        self.check(unsafe {
            prototype_tool_channels(
                self.0.as_ptr(),
                address,
                0,
                u64::MAX - 1,
                std::ptr::null_mut(),
                0,
                &mut count,
            )
        })?;
        (0..count)
            .map(|index| self.tool_channels(address, 0, index as u64))
            .collect()
    }

    pub fn edit_tool_group(
        &mut self,
        address: ExtensionAddress,
        index: u64,
        channels: &[u32],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_tool_groups(
                self.0.as_ptr(),
                address,
                index,
                channels.as_ptr(),
                channels.len(),
            )
        })
    }

    pub fn assign_tool(
        &mut self,
        address: ExtensionAddress,
        index: u64,
        channels: &[u32],
        enabled: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_tool_assign(
                self.0.as_ptr(),
                address,
                index,
                channels.as_ptr(),
                channels.len(),
                enabled,
            )
        })
    }

    pub fn insert_tool(
        &mut self,
        address: ExtensionAddress,
        channels: &[u32],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_tool_add(self.0.as_ptr(), address, channels.as_ptr(), channels.len())
        })
    }

    pub fn edit_tool(
        &mut self,
        address: ExtensionAddress,
        index: u64,
        name: Option<&str>,
        gain: Option<f32>,
    ) -> Result<(), String> {
        let name = name
            .map(CString::new)
            .transpose()
            .map_err(|_| "Tool name contains NUL")?;
        self.check(unsafe {
            prototype_tool_edit(
                self.0.as_ptr(),
                address,
                index,
                name.as_ref().map_or(std::ptr::null(), |name| name.as_ptr()),
                gain.as_ref().map_or(std::ptr::null(), |gain| gain),
            )
        })
    }

    pub fn move_tool(
        &mut self,
        address: ExtensionAddress,
        from: u64,
        to: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_tool_move(self.0.as_ptr(), address, from, to) })
    }

    pub fn remove_tool(&mut self, address: ExtensionAddress, index: u64) -> Result<(), String> {
        self.check(unsafe { prototype_tool_remove(self.0.as_ptr(), address, index) })
    }
}
