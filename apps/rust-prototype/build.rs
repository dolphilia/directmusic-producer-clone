fn main() {
    println!("cargo:rerun-if-env-changed=PRODUCER_PROTOTYPE_NATIVE_DIR");
    let native = std::env::var("PRODUCER_PROTOTYPE_NATIVE_DIR")
        .expect("build the producer_rust_prototype target through the root CMake project");
    println!("cargo:rerun-if-changed={native}/libproducer_prototype_bridge.dylib");
    println!("cargo:rustc-link-search=native={native}");
    println!("cargo:rustc-link-lib=dylib=producer_prototype_bridge");
    println!("cargo:rustc-link-arg=-Wl,-rpath,@loader_path");
    println!("cargo:rustc-link-arg=-Wl,-rpath,@loader_path/..");
}
