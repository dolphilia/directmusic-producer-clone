mod bridge;
mod classic;
mod device;
mod drawing;
mod gui;
mod workspace;

use std::io::Write;
use std::path::Path;
use std::process::ExitCode;
use std::time::{Duration, Instant};

use bridge::Session;

fn open_probe_output(
    session: &mut Session,
    backend: &str,
    device_name: Option<&str>,
) -> Result<Option<device::CpalOutput>, String> {
    let requested_frames = device::requested_output_frames()?;
    match backend {
        "juce" => {
            if requested_frames.is_some() || device_name.is_some() {
                session
                    .configure_juce_output(requested_frames.unwrap_or(512) as i32, device_name)?;
            }
            Ok(None)
        }
        "cpal" => device::CpalOutput::open(session, device_name, requested_frames.unwrap_or(512))
            .map(Some),
        _ => Err("Probe backend must be juce or cpal".into()),
    }
}

fn run(args: &[String]) -> Result<(), String> {
    if args.is_empty() || args == ["--cpu"] {
        return gui::run(None, String::new(), !args.is_empty(), false, 900.0, None);
    }
    if let [mode, identifier, state @ ..] = args
        && mode == "--probe-plugin"
        && state.len() <= 1
    {
        return gui::run(
            None,
            String::new(),
            false,
            false,
            900.0,
            Some((identifier.clone(), state.first().map(Into::into))),
        );
    }
    if let [mode, project, segment, options @ ..] = args
        && mode == "--gui"
        && options
            .iter()
            .all(|option| matches!(option.as_str(), "--cpu" | "--cpal" | "--wide"))
    {
        return gui::run(
            Some(project.into()),
            segment.clone(),
            options.iter().any(|option| option == "--cpu"),
            options.iter().any(|option| option == "--cpal"),
            if options.iter().any(|option| option == "--wide") {
                1280.0
            } else {
                900.0
            },
            None,
        );
    }
    if args == ["--audio-inputs"] {
        for name in device::input_devices()? {
            println!("{name}");
        }
        return Ok(());
    }
    if let [arg, milliseconds] = args
        && arg == "--cpal-input-probe"
    {
        let duration = milliseconds.parse().map_err(|_| "Invalid duration")?;
        println!("{}", device::input_probe(Duration::from_millis(duration))?);
        return Ok(());
    }
    if args == ["--audio-devices"] {
        for name in device::output_devices()? {
            println!("{name}");
        }
        return Ok(());
    }
    let [mode, project, segment, params @ ..] = args else {
        return Err("Usage: producer-prototype --inspect|--edit-check|--audio-probe|--export-wave PROJECT SEGMENT [ARGUMENTS]".into());
    };
    let mut session = Session::new()?;
    session.use_cli_plugin_loading()?;
    session.open(Path::new(project), segment)?;
    match (mode.as_str(), params) {
        ("--inspect", []) => {
            println!("{} | {} ticks", session.name(), session.length());
            for note in session.notes()? {
                println!(
                    "track={} index={} tick={} length={} pitch={} channel={} velocity={}",
                    note.track,
                    note.index,
                    note.tick,
                    note.length,
                    note.pitch,
                    note.channel,
                    note.velocity
                );
            }
        }
        ("--edit-check", [offset, tick]) => {
            let offset: usize = offset.parse().map_err(|_| "Invalid note offset")?;
            let tick: i64 = tick.parse().map_err(|_| "Invalid tick")?;
            let before = session.notes()?;
            let old = *before.get(offset).ok_or("Note offset is out of range")?;
            let index = session.move_note(old, tick)?;
            let moved = session.notes()?;
            let expected = bridge::Note { tick, index, ..old };
            if !moved.contains(&expected) || moved == before {
                return Err("The edit did not put the note at the requested tick".into());
            }
            session.undo()?;
            if session.notes()? != before {
                return Err("Undo did not restore the original notes".into());
            }
            session.redo()?;
            if session.notes()? != moved {
                return Err("Redo did not restore the edit".into());
            }
            session.save()?;
            println!("Saved note at tick {tick} after Undo and Redo");
        }
        ("--rename", [name]) => {
            session.rename(name)?;
            session.save()?;
            println!("{}", session.name());
        }
        ("--audio-probe" | "--cpal-probe", [milliseconds, options @ ..]) if options.len() <= 2 => {
            let frames = options
                .first()
                .map(|value| {
                    value
                        .parse::<i32>()
                        .map_err(|_| "Invalid requested block length")
                })
                .transpose()?;
            if frames.is_some_and(|frames| frames <= 0) {
                return Err("The requested block length must be positive".into());
            }
            let device_name = options.get(1).map(String::as_str);
            let cpal = if mode == "--cpal-probe" {
                Some(device::CpalOutput::open(
                    &mut session,
                    device_name,
                    frames.unwrap_or(512) as u32,
                )?)
            } else {
                if let Some(frames) = frames {
                    session.configure_juce_output(frames, device_name)?;
                }
                None
            };
            let duration = milliseconds.parse().map_err(|_| "Invalid duration")?;
            session.play()?;
            std::thread::sleep(Duration::from_millis(duration));
            let sounding = session.audio_status()?;
            session.stop()?;
            std::thread::sleep(Duration::from_millis(150));
            let stopped = session.audio_status()?;
            println!("Playing: {sounding:?}\nAfter Stop: {stopped:?}");
            if let Some(output) = cpal {
                let errors = output.errors();
                println!("CPAL: {} · {}", output.description, output.metrics());
                drop(output);
                session.close_external_output();
                if errors != 0 || sounding.external_callback_drops != 0 {
                    return Err("The CPAL output reported stream errors or dropped blocks".into());
                }
            }
            if !sounding.ready || sounding.nonzero_frames == 0 || stopped.last_peak != 0.0 {
                return Err("The probe did not observe sound followed by silence".into());
            }
        }
        ("--cpal-cycle", [first, second]) => {
            for name in [first, second, first] {
                let output = device::CpalOutput::open(&mut session, Some(name), 512)?;
                session.play()?;
                std::thread::sleep(Duration::from_millis(700));
                let sounding = session.audio_status()?;
                session.stop()?;
                std::thread::sleep(Duration::from_millis(180));
                let stopped = session.audio_status()?;
                println!(
                    "{} | {sounding:?} | after Stop: {stopped:?}",
                    output.description
                );
                let errors = output.errors();
                drop(output);
                session.close_external_output();
                if sounding.nonzero_frames == 0 || stopped.last_peak != 0.0 || errors != 0 {
                    return Err(format!("CPAL cycle failed on {name}"));
                }
            }
            let unavailable = "No matching output device for the prototype";
            match device::CpalOutput::open(&mut session, Some(unavailable), 512) {
                Ok(_) => return Err("An unavailable output unexpectedly opened".into()),
                Err(error) => println!("Device selection error: {error}"),
            }
            session.play()?;
            std::thread::sleep(Duration::from_millis(700));
            let recovered = session.audio_status()?;
            session.stop()?;
            if recovered.nonzero_frames == 0 {
                return Err("JUCE output did not recover after the CPAL test".into());
            }
            println!("JUCE after CPAL: {recovered:?}");
        }
        ("--cpal-reconnect", [name]) => {
            let output = device::CpalOutput::open(&mut session, Some(name), 512)?;
            session.play()?;
            std::thread::sleep(Duration::from_millis(650));
            let sounding = session.audio_status()?;
            if sounding.nonzero_frames == 0 {
                return Err("The selected output did not play before removal".into());
            }
            println!(
                "Ready for device removal: {} · {sounding:?}",
                output.description
            );
            std::io::stdout()
                .flush()
                .map_err(|error| error.to_string())?;
            let deadline = Instant::now() + Duration::from_secs(12);
            let fault = loop {
                if let Some(fault) = output.fault() {
                    break fault;
                }
                if Instant::now() >= deadline {
                    return Err("CPAL did not report a fault after device removal".into());
                }
                std::thread::sleep(Duration::from_millis(40));
            };
            println!("{fault} · {}", output.metrics());
            drop(output);
            session.close_external_output();
            match device::CpalOutput::open(&mut session, Some(name), 512) {
                Ok(_) => return Err("The removed device could still be opened".into()),
                Err(error) => println!("Ready for device restoration: {error}"),
            }
            std::io::stdout()
                .flush()
                .map_err(|error| error.to_string())?;
            let deadline = Instant::now() + Duration::from_secs(12);
            let output = loop {
                match device::CpalOutput::open(&mut session, Some(name), 512) {
                    Ok(output) => break output,
                    Err(error) if Instant::now() >= deadline => return Err(error),
                    Err(_) => std::thread::sleep(Duration::from_millis(100)),
                }
            };
            session.play()?;
            std::thread::sleep(Duration::from_millis(650));
            let sounding = session.audio_status()?;
            session.stop()?;
            std::thread::sleep(Duration::from_millis(150));
            let stopped = session.audio_status()?;
            println!(
                "Reopened: {} · {sounding:?} · {}",
                output.description,
                output.metrics()
            );
            println!("After Stop: {stopped:?}");
            if sounding.nonzero_frames == 0 || output.errors() != 0 || stopped.last_peak != 0.0 {
                return Err("The restored output did not play and stop cleanly".into());
            }
        }
        ("--midi-input-probe", [input, backend]) => {
            let output = open_probe_output(&mut session, backend, None)?;
            session.select_midi_input(input)?;
            session.play()?;
            let deadline = Instant::now() + Duration::from_secs(3);
            while !session.audio_status()?.playing {
                if Instant::now() >= deadline {
                    return Err("Transport did not begin the MIDI probe".into());
                }
                std::thread::sleep(Duration::from_millis(5));
            }
            println!("MIDI probe ready");
            std::io::stdout()
                .flush()
                .map_err(|error| error.to_string())?;
            let deadline = Instant::now() + Duration::from_secs(3);
            let mut events = Vec::new();
            while Instant::now() < deadline && events.len() < 3 {
                events.extend(session.drain_midi_input());
                std::thread::sleep(Duration::from_millis(5));
            }
            session.stop()?;
            std::thread::sleep(Duration::from_millis(180));
            let stopped = session.audio_status()?;
            for event in &events {
                println!(
                    "tick={} channel={} status={:#04x} data1={} data2={}",
                    event.tick, event.channel, event.status, event.data1, event.data2
                );
            }
            println!("After Stop: {stopped:?}");
            if let Some(output) = output {
                drop(output);
                session.close_external_output();
            }
            if events.len() != 3 {
                return Err(format!(
                    "Expected three MIDI events, received {}",
                    events.len()
                ));
            }
            if stopped.playing || stopped.last_peak != 0.0 {
                return Err("The MIDI input probe did not stop cleanly".into());
            }
        }
        ("--midi-output-cycle", [backend, destination, first, second]) => {
            for name in [first, second] {
                let output = open_probe_output(&mut session, backend, Some(name))?;
                session.select_midi_output(destination)?;
                for pass in 1..=2 {
                    let previous = session.audio_status()?;
                    session.play()?;
                    std::thread::sleep(Duration::from_millis(650));
                    let playing = session.audio_status()?;
                    session.stop()?;
                    std::thread::sleep(Duration::from_millis(180));
                    let stopped = session.audio_status()?;
                    println!("{name} pass {pass}: playing {playing:?} · after Stop {stopped:?}");
                    if !playing.playing
                        || playing.nonzero_frames <= previous.nonzero_frames
                        || stopped.playing
                        || stopped.last_peak != 0.0
                    {
                        return Err(format!("The playback cycle did not complete on {name}"));
                    }
                }
                if let Some(output) = output {
                    let errors = output.errors();
                    println!("{name} CPAL: {}", output.metrics());
                    drop(output);
                    session.close_external_output();
                    if errors != 0 {
                        return Err(format!("CPAL reported {errors} stream errors on {name}"));
                    }
                }
            }
        }
        ("--capture-smf" | "--capture-wave", [path, backend, seconds, midi_destination @ ..])
            if midi_destination.len() <= 1 =>
        {
            let seconds = seconds.parse().map_err(|_| "Invalid capture timeout")?;
            let output = open_probe_output(&mut session, backend, None)?;
            if let Some(name) = midi_destination.first() {
                session.select_midi_output(name)?;
            }
            let wave = mode == "--capture-wave";
            if wave {
                session.arm_wave_capture(Path::new(path))?;
            } else {
                session.arm_midi_capture(Path::new(path))?;
            }
            session.play()?;
            let deadline = Instant::now() + Duration::from_secs(seconds);
            let mut heard = false;
            loop {
                let status = session.audio_status()?;
                heard |= status.nonzero_frames > 0;
                if heard && !status.playing {
                    println!("{status:?}");
                    break;
                }
                if Instant::now() >= deadline {
                    return Err(format!("Capture did not reach natural end: {status:?}"));
                }
                std::thread::sleep(Duration::from_millis(20));
            }
            if wave {
                std::thread::sleep(Duration::from_millis(100));
                session.finish_wave_capture()?;
            } else {
                session.finish_midi_capture()?;
            }
            if let Some(output) = output {
                let errors = output.errors();
                drop(output);
                session.close_external_output();
                if errors != 0 {
                    return Err(format!("CPAL reported {errors} stream errors"));
                }
            }
        }
        ("--export-wave", [path, begin, end]) => {
            let begin = begin.parse().map_err(|_| "Invalid start tick")?;
            let end = end.parse().map_err(|_| "Invalid end tick")?;
            session.export_wave(Path::new(path), begin, end, 48_000.0)?;
        }
        _ => return Err("Unsupported prototype arguments".into()),
    }
    Ok(())
}

fn main() -> ExitCode {
    match run(&std::env::args().skip(1).collect::<Vec<_>>()) {
        Ok(()) => ExitCode::SUCCESS,
        Err(error) => {
            eprintln!("{error}");
            ExitCode::FAILURE
        }
    }
}
