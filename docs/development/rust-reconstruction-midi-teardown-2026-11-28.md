# G-14 音声出力を閉じるときのMIDI消音

2026-11-28（日本時間）。G-13の展開候補はStage自然終了後、CPALの仮想宛先で全16チャンネルのCC64、CC123、CC120各0を2組以上出す試行があった。G-03の両経路とG-09のJUCEでも、基準419件の後に同じ48件が続いた。共用エンジンの出力停止はMIDI出力スレッドに非同期で消音を要求し、デバイスの破棄も消音を送るため、どちらが先に実行されるかで重複が変わる。[G-13の切り分け](rust-reconstruction-text-clipboard-2026-11-28.md#stageの描画音声と仮想core-midi) · [G-03とG-09の受信記録](rust-reconstruction-g-integration-2026-11-26.md)

出力スレッドは、48件すべての送信が受理されたリクエストの番号を保持する。破棄時に最新の音声停止リクエストまで完了していれば、重複する消音を送らない。送信未完了、送信失敗、出力先変更、停止後のMIDI送信では破棄時の消音が働く。音声コールバックからはアトミックに停止を通知し、送信状態は既存の出力ロック内で扱う。[共用MIDIの実装](../../modules/engine/src/midi_devices.cpp#L77)

別プロセスの仮想Core MIDI宛先に対して、Note Onとペダル保持を出した後、停止直後の破棄、停止の消音を受信した後の破棄、停止後に送信を再開してからの破棄を試験する回帰を既存の機器プローブに追加した。同じ検査をG-13のライブラリにリンクすると二重消音を検出した。修正後は3条件とも終端48件を1組受信し、既存の仮想入力・出力の切断と復帰も通った。Core Audioは内蔵スピーカー・48 kHz／256 framesで、残留ノート、入力・出力・収録キューの欠落は0件だった。[機器プローブ](../../tests/core_midi_probe.cpp#L18) · [修正前・修正後のJSONと回帰候補](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-work-path.txt)

ソースは `a4788270edaf7f785452203846cf51dbb68d2f4c`、固定JUCE 9.0.5、保存済みのRust差分と今回の `modules/engine/src/midi_devices.cpp` の差分を使用した。ルートの `macos-release` プリセットでarm64 Releaseをクリーンビルドし、両アプリを作業ディスクに確保した。最新C++ ReleaseのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。CTest 158件とRust 4件はすべて成功した。機器プローブは同じBuildのライブラリに、別プロセスの宛先を使う確定版の試験ソースをリンクして実行した。[ソーススナップショット・差分と構成ログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-work-path.txt)

Rustの署名を照合したクリーンZIPのSHA-256は `0864c957d8f768a28675f9df77cceb0c98924300a33455874f8d7f3d77659b6a`、展開後の実行ファイルは `6892bcd4bf230a3aee83a790dc0f4b6586dbeb7b222114de43bebea88d2d78de`。同じStageをJUCE／CPAL・48 kHz／512 framesで自然終了まで演奏した。両経路で終端の48件を含む371件が順序・値とも一致した。従来の419件と比べた差は終端の重複48件だけだった。仮想入力のNote On、CC11、Note Offは値と順序が一致し、演奏SMFはWGUI-17の `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a` とバイト一致した。各経路は24秒・18,432 tick、DLS 1,008,000 frames、Wave 504,000 frames、処理期限超過・欠落0、終端ピーク0だった。[Stage入力、受信順、SMF、Core Audioのログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-work-path.txt)

同じ展開候補で、内蔵スピーカーとEV2785の両方を48 kHz／256 framesで選択し、各経路・各機器でStageの再生と650 ms後の停止を2回ずつ行った。8試行すべてでノート48の発音後にSustain Off、All Notes Off、All Sound Offがこの順で仮想宛先に届いた。Note Onから最初の消音までの測定値は646.089〜659.744 ms。停止後のピークは0、処理期限超過、コールバックとMIDI監視の欠落は0だった。新しいC++ ReleaseとRust展開候補でS2〜S6の範囲WAV計6本を再比較し、すべてバイト一致した。[音声出力切替と範囲WAVの入力・ログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-work-path.txt)

両アプリを別々のS5作業コピーで通常起動した。現行C++版のTransportから先頭再生し、`日本 Beat Cue` と768 tickの `S5 verified 8`、2秒での自然終了を確認した。C++版の文書音声診断でもStop後のピークは0だった。Rust展開候補はRetina 2倍・1280 pt・CPU描画で通常のPlayから3,072 tick・2秒で自然終了した。Project保存と別起動後もScene Arrangementの選択と両方の歌詞を復元し、通常のPlayから同じ位置で自然終了した。両回ともJUCE 48 kHz／512 framesの非ゼロ出力は35,439 frames、DLSは36,000 frames、期限超過・欠落は0だった。[作業コピー、画像とコールバック](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-work-path.txt)

同じ展開候補、Stage、DLS／Wave、内蔵スピーカーで、Retina 2倍の900／1280 pt、48 kHz／256・512 framesの12条件を測った。再生中のスクロール・ズームの描画p95はGPU＋JUCEが3.664〜8.093 ms、CPU＋JUCEが25.260〜33.877 ms、GPU＋CPALが7.388〜7.874 msだった。最大コールバックは1.780 ms。全条件で再生・停止・再開、期限超過と欠落0、停止後のピーク0を確認した。実音の録音・聴取、音声機器の物理切断・復帰、物理MIDIは継続項目。[描画とコールバックの測定値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-stage-performance-summary.json)

CT2000X8に両アプリと検証資料を複製し、424ファイルのSHA-256と、修正前プローブの主要3ファイルを照合した。Rust展開アプリは保管先でも署名検証を通過した。比較用C++版はビルド時の実行ファイルとリソースをそのまま保管した。ビルド時のリンク署名にはリソース封印が付かないため、アプリ全体はファイルの一致で照合した。[保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-archive-path.txt)
