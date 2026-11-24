# GUI-06A Segment TriggerとScript Trackの編集・再演奏

2026-11-12（日本時間）。原版の同梱Help（D）に沿って、Segment／Motifの参照設定をSegmentとBoundaryの2タブに分けた。Script Routine PropertiesにはScript別のRoutine候補、3つのTiming、Start TimeとBelongs Toを置いた。Timelineのセルから編集でき、トラックのPropertiesではTrack Group AssignmentとEnable Playを扱う。Windows調査での実操作は追加一覧までで、Mac側の検証には合成Projectを使った。[原版の調査とHelp図](../../legacy/windows/docs/analysis/original-gui/seg-14-control-triggers-script.md) · [合成Projectの生成](../../local/evidence/gui06a-timed-events/fixture.cpp)

| macOS Releaseでの操作 | 照合した結果 |
| --- | --- |
| 空のSegment Triggerから参照を選択 | 未選択の間はOKが無効。SegmentとMotifを切り替えると各候補が有効になった。PrimaryではControlling Segmentが無効。Styleを選んでCancelすると未編集状態に戻った |
| Child PulseをSecondaryとして置き、TriggerのBoundaryだけをDefaultからNext Beatへ変更 | Triggerの物理時刻960、論理時刻768を保持した。変更前後の親Segmentの差は `sgih` の1バイトで、フラグが `0x4080` から `0x1080` になった。Child Pulseの既定Barline、Start 768 ticksとファイル全体は保持した |
| Trigger StyleのAccentをMotifとして配置 | StyleとMotifの候補を経由して3072 ticksに置いた。`DMRF` のクラス、GUID、相対ファイル名と `snam` のAccentを確認した。Child Pulseの参照はSegmentのクラスとGUIDを保持した |
| Script Trackへ `<None>` を挿入してScriptを選択 | Script未割当ではRoutineが無効。Other ScriptにはOtherが出て、選択後のCancelは元のイベントを保持した。Cue Scriptを選び直してSoundを確定した |
| At Time Stamp、Start Time 2:3:96、Belongs To 2:2を確定 | `scrh` のTiming 4、物理4704 ticks、論理3840 ticksと、`scrn` のSoundを保存した。別の位置に置いた `<None>` はUndo／Redoを通して残した |
| 保存・終了・別プロセスで再読込 | Next Beat、Cue Script／Sound、2つの時刻とAt Time Stampを確認した。Projectと参照先を含む7ファイルが再演奏後も初回保存と一致した |

Start TimeとBelongs Toは別々に確定する。Belongs Toを編集しない場合は既存文書の拍内tickも保持する。Boundaryの上書きと参照変更は親Segmentのイベントに作用する。元の参照が一覧で解決できない場合は保存済みの参照を残す。Scriptの未割当セルは、Macで `scrh` だけを持つ編集用イベントとして保存し、再生時は呼び出さない。これはHelpの空セルを保持するための推定（I）。原版の保存形式の照合は割当済みのイベントまで。[SDKのSegment Item Header](https://documentation.help/DirectMusic/dmusiosegmentitemheader.htm) · [SDKのScript Track List](https://documentation.help/DirectMusic/documentation.pdf#page=1182)

同じProjectを別起動して再演奏すると、48 kHzのCore Audio callbackでDLS 48,000 frames、Script起動のWave 12,719 framesを生成し、4秒で自然終了した。Soundは1回だけ実行され、メッセージは `Cue reached`、エラーは0件。範囲WAVは192,000 frames。Child Pulseはframe 48,000、Accentは96,000から発音した。SoundのWaveはオフライン配送の次のframe 147,001から始まった。DLS原音・Wave PCM・終了時のフェードから左右を独立に計算し、全サンプルの最大int16誤差は0だった。[別起動のTimeline](../../local/evidence/gui06a-timed-events/02-reopened.png) · [Core Audioの結果](../../local/evidence/gui06a-timed-events/reopened.json) · [範囲WAV](../../local/evidence/gui06a-timed-events/output/Timed%20Events.wav) · [独立照合](../../local/evidence/gui06a-timed-events/verify.py) · [検証結果](../../local/evidence/gui06a-timed-events/verified.json)

CTestはDebug／Release各141件、core ASan／UBSan 140件成功。未割当イベントの保存・割当・発音対象からの除外、TrackのEnable Play、既存の3種の配送と時刻は回帰試験でも検査した。Quick responseとBefore Time Stampは今回のReleaseでは候補表示まで確認し、配送の実行には従来の検証を適用する。音響録音・聴取はR0-04に残る。次はGUI-06BのAudioPathと参照・拡張エディターをS5・S6へつなぐ。[Script配送の既存検証](reconstruction-r6-script-track-2026-11-11.md) · [拡張エディターの受入](../plans/original-gui-fidelity-plan.md#専用エディターと統合の比較順)
