# G-13 共通テキスト欄のOSクリップボード

2026-11-28（日本時間）。現行Mac版は `a4788270edaf7f785452203846cf51dbb68d2f4c` のarm64 Releaseで、実行ファイルのSHA-256は `cf5de7a3712a329fc8b72d42a6a64c9da37bafbd2c7b57ca12eb8760e2495a34`。G-12で、現行版のLyric PropertiesはCommand＋Vで選択を置換でき、Rust版の同じ操作では編集欄が変化しないことを確認した。[G-12の比較](rust-reconstruction-timeline-captions-2026-11-28.md#次の照合)

Rustの共通テキスト欄でCommand＋X／C／Vを処理し、C ABIを介して既存JUCEの `SystemClipboard` を呼ぶようにした。Cut／Copyは選択文字列を使い、Pasteは挿入位置または選択範囲に適用する。単一行の欄は改行を空白にし、複数行のScript SourceはCRLFを改行に揃える。履歴への登録は各フォームの既存の確定操作に従う。IME変換中の入力の扱いと、Timelineの音符やイベントのClipboardの入口を引き継ぐ。[共通テキスト欄](../../apps/rust-prototype/src/gui.rs#L3185) · [C ABI](../../apps/rust-prototype/bridge.cpp#L4973)

別々に複製したS5の `Script Audition Proof.pro` で、2拍目の `日本 Beat Cue` の先頭2文字を選び `境界` を貼り付けた。現行版のダブルクリックと、Rustの1280 pt・Retina 2倍・CPU描画の右クリック → Propertiesから、両方で `境界 Beat Cue` を確認した。RustではEscで元の歌詞へ戻り、再度貼り付けて確定すると左の `Scene cue` と右の768／768 tickを保持した。両版が保存したSGPはバイト一致した。SHA-256は `760d252e1521297dc941fbb36030c001773b90ed6b9b38bbd3e504d47e4cf45f`。[作業コピーと候補のハッシュ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-work-path.txt)

S1の `Close Study.pro` では、Rustの900 pt・Retina 2倍・GPU描画でBravoの名前全体をCutして空欄にし、Pasteで `Bravo` を復元した。Copyと末尾へのPasteで `BravoBravo` を作り、Escで `Bravo` とTimelineのフォーカスに戻った。Trigger行の `Embedded Cue` を別の拍に通常のCommand＋C／Vで複製し、UndoしてからProjectを保存した。Alpha／Bravoの両SGPが入力とバイト一致した。[S1の作業コピーと保存値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-work-path.txt)

同じ差分を固定ソースからarm64 Releaseでクリーンビルドした。CTest 158件とRust 4件が成功し、展開後のアプリ署名を検証した。ZIPのSHA-256は `23f8090c652bae87e5d11cf8b3387019399bf4300e1736aa590fd83fd25ad4a8`、Rust実行ファイルは `896e58fb7c7164c0b01feaf045086e33e342e4000c3f1c7ae61776e0501973f8`。展開候補の1280 pt・CPU描画でS5の日本語貼り付けとProject保存を繰り返し、現行版と同じSHA-256を得た。900 pt・CPU描画の別起動で2件の歌詞を復元し、通常のPlayで3,072 tick・2秒の自然終了、JUCE 48 kHz／512 framesで非ゼロ出力35,439 frames、DLS 36,000 frames、期限超過・欠落0を確認した。S2〜S6の範囲WAV計6本は現行版とバイト一致した。[クリーン候補、コールバックとWAV](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-work-path.txt)

同じ展開候補のScript SourceでCRLFの3行と空行を貼り付け、改行と空行の保持を確認した。Escで閉じた後、編集画面を開き直すと元の `Sub StartScene` があり、作業Projectの `Scene Controller.spp` は入力とバイト一致した。[Script Sourceの作業コピー](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-work-path.txt)

## Stageの描画・音声と仮想Core MIDI

同じ展開候補、Stage、DLS／Wave、内蔵スピーカーを使い、Retina 2倍の900／1280 ptで48 kHz／256・512 framesの12条件を計測した。再生中のスクロール・ズームの描画p95はGPU＋JUCEが7.004〜7.924 ms、CPU＋JUCEが24.695〜31.816 ms、GPU＋CPALが6.982〜8.560 msだった。最大コールバックは1.073 ms。全条件で再生・停止・再開、処理期限超過・外部コールバック・MIDI監視・Wave読み込みの欠落0、停止後のピーク0を確認した。[12条件の計測値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-stage-performance-summary.json)

JUCEとCPALの48 kHz／512 framesで仮想Core MIDIを送受信し、24秒・18,432 tickの自然終了、DLS 1,008,000、Wave 504,000 frames、期限超過と欠落0を確認した。両経路の演奏SMFはWGUI-17のSHA-256 `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a` とバイト一致した。仮想入力のNote On、CC11、Note Offは両経路で値と順序が一致した。[音声と仮想MIDIの採取先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-work-path.txt)

仮想宛先の受信はJUCEが419件。CPALは初回と再試験で467件だった。先頭419件はG-11と値・順序が一致し、末尾48件は全16チャンネルのCC64、CC123、CC120各0だった。同じ条件でG-11のCPALを再試験すると419件で、取得した全メッセージの一致判定は保留とした。現行の共用エンジンでは出力停止がMIDI出力スレッドへ消音を要求し、MIDIデバイスの破棄処理からも消音を送る。次に停止・出力切替・破棄でそれぞれの呼び出しを区別し、ノートを保持した停止や出力先変更でも消音を維持して再試験する。[受信順・末尾の内訳・再試験](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g13-stage-midi-tail.log) · [共有エンジンの出力停止](../../modules/engine/src/audio_player.cpp#L192) · [MIDIデバイスの破棄](../../modules/engine/src/midi_devices.cpp#L81)

## 次の照合

IME追試では操作を送った時点で入力が英字のままで、今回の候補でのmacOS日本語変換は未確認。日本語ローマ字入力に切り替わったことを実機で確認してから、変換中の選択置換、候補位置とフォーカス、確定・取消し後のPasteを再試験する。次は共通テキスト欄の右クリックメニュー、Script Sourceの貼り付け後の確定・別起動・実行を現行版と照合し、同じ展開物で未確認の通常操作、音声と配布検証を続ける。[G-11の日本語変換記録](rust-reconstruction-script-paste-2026-11-27.md#展開rust候補の日本語imeとaccesskit)
