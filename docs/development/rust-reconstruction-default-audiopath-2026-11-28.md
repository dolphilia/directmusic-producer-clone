# G-23 TransportのDefault AudioPath

2026-11-28。G-22に続き、ソース `a4788270edaf7f785452203846cf51dbb68d2f4c` と共用Core MIDI出力の記録済み差分に対応する現行arm64 Releaseを使った。実行ファイルのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。G-22の発音配置から、120 BPM・4秒の `AudioPath Tone` を持つ `AudioPath Study.pro` を作った。同じProject一式をA・Bと両アプリ用に別々の場所へコピーした。`Quiet` は通常の入力の `Project Mono.aup` を −6 dB に変更した比較用コピーで、AudioPathのGUIDと他の素材を保持した。[入力と設定、比較バンドルの索引](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g23-work-path.txt) · [現行版の固定差分](rust-reconstruction-midi-teardown-2026-11-28.md)

## 現行版の通常操作と基準PCM

View → Transport Optionsの `Default AudioPath` に独立したProjectのAudioPathと5つのプリセットが並ぶ。初回のAでは `Standard Stereo & Reverb` が選択された。`No Default Audiopath` にするとPlay From Startを押してもTransportは0秒で停止を保持した。`Standard Stereo` で再生を始め、演奏中に `Project Mono.aup: Project Mono` を選んでも4.000秒で自然終了した。初めて開いたBはReverbを選択しており、BでStereoを選択してAに戻るとProjectのAudioPathを復元した。引数なしの再起動でもAのProjectのAudioPathを復元した。設定ファイルにはProjectパスごとにプリセット番号またはAudioPathのGUIDが記録された。[現在の設定と監視ログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g23-work-path.txt)

0〜6,144 tickの範囲WAVは48 kHz・16-bit stereoで192,000 frames。Mono素材のため、Stereo、3D Dry、Mono、無指定とProjectの等倍Monoは `90d35a96c81b0998279bbde9e8109be1e10396433eba6d0879e7ae0544ec0daa` に一致した。Reverbは `cd62929c0024c430a2b5d74b42b402cec9d7103e6bfd8d37cd6a7128cb5021da` で、3.6秒以降のピークはint16で93。−6 dBのProject AudioPathではピークが2,083から1,045へ変わり、SHA-256は `782b01f420154c415bd04a25367affada66c631baa92aeb7bee7f8ea000107f3` だった。ReverbでPlayしてから2.624秒までに次回用の選択をStereoへ変えた演奏を、Wave/MIDI Export Toolbarから収録した。先頭の無音38,400 framesを除いた4秒間のPCMは、現行版のReverb範囲WAVとバイト一致した。[基準WAVと独立読取](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-default-audiopath-2026-11-28.hJLPV1/current/ranges.json>)

## Rustの接続

View → Transport OptionsにWindowsクラシックの共通部品で選択を追加した。Projectごとの設定はアプリのWorkspace設定に記録し、独立したAudioPathはGUIDで解決する。新規Projectの既定は現行版と同じStereo & Reverb。選択した経路をC ABI経由で既存のAudioPath組み立てに渡し、Primaryの開始時にはそのときの経路を保持する。Secondary・Transition・Scriptの再生、範囲WAV、FileOutputの経路解決でも共用の再生処理を使う。既存の診断用CLIの初期状態はStereoを維持し、過去のS2〜S6の範囲回帰を引き継ぐ。[選択と保存](../../apps/rust-prototype/src/gui/commands.rs) · [共用再生処理への接続](../../apps/rust-prototype/bridge.cpp)

## 展開候補の通常操作と別起動

固定ソースとJUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd` からarm64 Releaseをクリーン構成した。C++・Rustのビルド、CTest 158件、Rustテスト8件、ZIP展開後の厳格な署名検証が成功した。Rust実行ファイルは `9d9e961d863f3ee84ce89ecb68fae3319609470ec235e64e5f56936bb6b28118`、ブリッジは `83a7afb5aa44bcaab40876d11cc037cd2430a5ecfee566570a880d67a0407c1e`、ZIPは `7d6b4c9fa8f11ef6db6f6a414c8ce62bb0d93ef6a71ccf320efaa68c9e4e8bb7`。[ソース、構成、テスト、候補と署名](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g23-clean-path.txt)

Retina 2倍・1280 ptのGPUで展開候補を開き、設定行のアクセシビリティ上の名前と値、展開時の6候補、選択状態を確認した。Aで `No Default Audiopath` にしてPlayを押すと停止を保持した。Reverbで録音とPlayを始めて2.946秒以内に次回用のStereoを選択し、収録した4秒間を現行版の演奏とともに独立照合した。録音開始前後の無音をそろえたPCMは両版のReverb範囲出力 `5244f24a6c219060a6b9697dc847bb67aac4d7b15ea0e7c5b399e8cf76b987f2` とバイト一致した。File → Export AudioのStereo、Reverb、Projectの−6 dBのWAVも、それぞれ現行版と全バイト一致した。[範囲WAVと演奏PCMの独立照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-default-audiopath-2026-11-28.hJLPV1/gui-comparison.json>)

AをStereo、BをMono、QuietをProjectのAudioPathにして通常終了した。設定の作業コピーで900 ptを指定し、Project引数なしのCPU起動でQuietと選択済みAudioPathが復元された。ドロップダウンをEscで閉じると選択が保持された。Quietの再演奏ではWave 72,000 frames、4.000秒の自然終了を確認した。収録の前後の無音をそろえた4秒間のPCMは現行版の−6 dB出力とバイト一致した。AとBを開き直すとそれぞれStereoとMonoを復元した。GPU・CPUとも同じ内蔵出力のJUCE 48 kHz／512 framesで、コールバック期限超過・ストリーム欠落・停止後ピークは0。両版のA・B・Quietの各Projectは操作前の6ファイルのSHA-256を保持した。[CPUの別起動と演奏の独立照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-default-audiopath-2026-11-28.hJLPV1/rust/reopen-wav-audit.json>)

同じ展開候補とQuietをGPU・1280 ptのCPAL内蔵出力48 kHz／512 framesで別起動した。ProjectのAudioPathを復元し、通常の収録とPlayで4.000秒の自然終了、Wave 72,000 frames、コールバック期限超過・外部コールバック欠落・ストリーム欠落・停止後ピーク0を確認した。4秒のPCMはJUCEと現行版の−6 dB出力にバイト一致した。別入力のEmbeddedは同じ−6 dBのAudioPathをSegment側で有効にした。両版のTransportはReverbのままで、書き出した範囲WAVは−6 dBの基準とバイト一致した。S2〜S6の範囲WAV 6本も同じ展開候補で現行版と一致した。[CPALの収録照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-default-audiopath-2026-11-28.hJLPV1/rust/cpal-wav-audit.json>) · [入力と出力](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g23-work-path.txt)

G-23の次回再生用AudioPathの選択・復元と、演奏・範囲WAVの照合を受け入れた。長期保管した333ファイルのSHA-256と展開アプリの署名を確認した。次はPerformanceのAudioPathにあるWaves ReverbのInGainをParameter Controlの選択・曲線編集・別起動・発音と照合する。通常演奏のWAVはアプリ出力の収録。音響録音・聴取と物理MIDIは統合試験へ引き継ぐ。[長期保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g23-archive-path.txt) · [Parameter Controlの過去の比較](rust-reconstruction-f-execution-2026-11-26.md#f-04-parameter-control)

## G-24 Performance AudioPathのInGain

G-23の4秒の音源配置に空のParameter Control Trackを加え、`Performance Parameter Study.pro` を現行版とRust版用に複製した。現行版をStereo & Reverbで開き、Parameter Control行の右クリック → Add New Parameter → DMOs → `from the Performance's active audiopath` を選んだ。Object `WavesReverb` とParameter `InGain` を確定してSegmentを保存した。独立RIFF読取でStage `0x6100`、全PChannel `0xfffffffb`、Buffer 1、クラス `87fc0268-9a55-4360-95aa-004a1d9de26c`、Parameter 0、曲線0件を確認した。保存SGPのSHA-256は `a7e6655dd00d0a80e4f507cd68a3064f66a1fc39e54390e3be9698bc2ee8c441`。Rust用のコピーは編集前の入力を保持した。[G-24の入力、準備コードと保存値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g24-work-path.txt)

現行版のInGain行では右クリックのDraw Curveが無効で、空の曲線領域をダブルクリックすると0〜768 tickのLinearを1.0→1.0、Stored Valueで挿入できた。現行版の保存物を複製し、共用RIFF編集で0〜3,072 tickのSineを−24→−6、Stored Valueにした比較入力も作った。曲線なし、通常操作で挿入した曲線、Sineの3本を現行版の同じStereo & Reverbで0〜6,144 tick書き出すと、48 kHz・16-bit stereoのWAVはすべて `cd62929c0024c430a2b5d74b42b402cec9d7103e6bfd8d37cd6a7128cb5021da` でバイト一致した。現行版の共用再生処理はInGainを互換データとして保持し、演奏には経路の既定ゲインを使う。この比較では曲線の編集・保存と、同じ設定の再生結果を受入条件にする。[曲線の独立読取とWAV照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-performance-parameter-2026-11-28.fsuTGa/current/curve-audit.json>) · [共用処理の判断](../../modules/formats/src/param_control.cpp:512)

### Rustの通常操作と保存

現行版と同じParameter Control行の右クリックから `Add New Parameter…` を開く。DMOsとToolsを分け、Stage、Object、PChannels、ParameterをWindowsクラシックの共通部品で描画した。PerformanceのStereoではObject、Parameter、OKが無効で、Stereo & Reverbでは `WavesReverb` と `InGain` が選べた。確定時にも共用コードで現在のAudioPathを再確認する。ドロップダウンのフォーカスと展開、Escでの選択保持、ダイアログの取消しで履歴が増えないこと、追加のUndo／Redoを確認した。実画面で矢印が代替グリフになったため、共通のボタンと図形の矢印を使った。狭いレーンでは対象名と `InGain` を縦に並べ、負の値でも曲線の区間が見えるようにした。[Rustの画面と操作](../../apps/rust-prototype/src/gui/parameters.rs) · [共用RIFFと履歴への接続](../../apps/rust-prototype/bridge.cpp)

Retina 2倍・1280 ptのGPUで最終ZIPの展開アプリを使い、空レーン、ダブルクリックで加えた既定曲線、編集したSineの順に保存した。右クリックのDraw Curveは無効で、ダブルクリックとCurve Propertiesから曲線を開けた。曲線の取消しは−24を保持し、Delete Parameter(s)のUndoでレーンと曲線を復元した。独立RIFF検査で3種類のレーン・曲線チャンクを照合し、SGP全体も両版でバイト一致した。空レーンは `a7e6655d…`、既定曲線は `f6002857…`、Sineは `16d082d8…`。通常終了後、Project引数なしで900 ptのCPU描画を起動し、WorkspaceとAudioPath、0〜3,072 tick、−24→−6、Sine、Stored Valueを復元した。[保存物と独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g24-accepted-audit.json)

### 再演奏と配布候補

Rust版のFile → Export Audioで現行版と同じ範囲WAVが得られた。内蔵出力48 kHz／512 framesで、GPU＋JUCE、CPU＋JUCE、GPU＋CPALを同じ展開アプリと編集後のProjectで比較した。通常再生はすべて6,144 tick・4.000秒で自然終了し、Wave 72,000 frames、処理期限超過・外部コールバック欠落・ストリーム欠落・停止後ピークは0だった。Wave/MIDI Export Toolbarで収録し、先行無音をそろえた192,000 framesのステレオPCMは、現行版の通常演奏と範囲出力の双方にバイト一致した。PCMのSHA-256は `5244f24a6c219060a6b9697dc847bb67aac4d7b15ea0e7c5b399e8cf76b987f2`。これはアプリ出力の収録で、音響録音と聴取はGの統合試験で扱う。[収録の照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g24-accepted-audit.json) · [機材と計測の作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g24-work-path.txt)

macOS 15.8.3（24H241）上で、現行版と同じコミット・共用Core MIDI差分と固定JUCEから作ったarm64 Releaseを検証した。CTest 158件、Rust 8件、S2〜S6の範囲WAV 6本とVelocity Gainの範囲WAVが成功した。Rust実行ファイルのSHA-256は `50f646f465ac9648cbd0868f5fd2169fd54561c93d6fc489b39bfde73f34b301`、ブリッジは `d11cf46c78799107d137456f95952e7587b1c79f7dafec17c5fa1edfd8fb781a`、ZIPは `ff19940ff687c88b68d9dcb12882f965ae61fdadb1db92a746fb45be93da6f8e`。展開後の厳格な署名検証と、CT2000X8へ複製した305件のSHA-256・リンク先・展開署名を確認した。[固定ソース、ビルドと回帰の索引](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g24-clean-path.txt) · [長期保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g24-archive-path.txt)

InGainの対象選択、曲線の保存と別起動、現在の再生出力との互換性を受け入れた。TransportのDefault AudioPathには、フォント次第で代替グリフになる矢印が残る。G-24で確認した共通の矢印を適用し、通常・押下・展開を追試する。Parameter Controlは引き続きWGUI-16-05のEcho Clock Timeと曲線の複数選択・ドラッグを照合する。[WGUI-16-05の比較記録](wgui-16-05-2026-11-21.md)

### G-25 Default AudioPathの共通描画

最新C++版のTransport Optionsは `ProducerToolbarComboBox` でDefault AudioPathを表示する。Rustでは同じ入口の矢印が代替グリフになっていた。Add Parameter、Curve Properties、Transportで、立体枠・フォーカス表示・押下を扱う共通ボタンと図形の三角矢印を使った。Retina 2倍・1280 ptのGPUで、通常表示、矢印を押した後の6候補と選択行、Escによる保持、StereoとReverbの確定、Projectを閉じた後の無効表示を確認した。続けてAdd Parameterを開き、両経路でObject、Parameter、OKの状態が対応することを確認した。試験Projectを開き直した後のInGainのSGPと範囲WAVはG-24の基準とバイト一致した。[現行版のツールバー](../../apps/desktop/src/Main.cpp) · [共通描画](../../apps/rust-prototype/src/gui/paint.rs) · [候補の試験資料](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g25-work-path.txt)

G-24のネイティブブリッジを使ってCargo ReleaseでRust側を構築した。日本語表示辞書も固定ソースに含め、Rustテスト8件と候補の厳格な署名検証に成功した。Rust実行ファイルは `ea053cc05a5cc47e6bfe09eb2db96cf6733f626e2770b1dc7cd128373ae9bf47`、ブリッジはG-24と同じ `d11cf46c78799107d137456f95952e7587b1c79f7dafec17c5fa1edfd8fb781a`。押下中の見た目は専用の静止画を採取していない。クリーンZIP候補には次の機能比較と合わせて取り込む。[ビルド・テスト・署名の索引](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g25-work-path.txt)

### WGUI-16-05のEcho比較基準

WGUI-16-05のSfxAlarmからLow、High、Early、Late、Musical、PriorMusicGuidを両版用に複製し、最新C++版 `4436f900…` とG-24の展開候補 `50f646f4…` で0〜2,248 tickのWAVを書き出した。6条件すべて48 kHzの出力がバイト一致し、Lowに対する変化最初のフレームはEarly 28,800、Late 52,800、Musical 18,750で一致した。後続の画面照合ではUse Clocktimeを切り替えてSGPのFlags、別起動の時刻・値、再演奏を確認する。現状のRust側はReference形式のEchoの曲線描画・Curve Propertiesを無効としている。C++版のトラックFlagsと時刻欄を通常画面で採り、同じ入力で曲線操作に接続する。[比較結果と作業コピーの索引](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g25-work-path.txt) · [現行版の操作条件](wgui-16-05-2026-11-21.md#use-clocktimeと音声)

同じC++版を `Display` の入力で開き、Echo1:WetDryMixの行ヘッダーを右クリックしてProperties → Flagsに進んだ。Enable Playをオンのまま、Use Clocktimeをオンからオフに切り替えて通常保存した。SGP `780aa9bc…` は編集前の `21c24e36…` から `trkx` の1ビットだけが変わり、Reference GUIDと2本の曲線を保持している。次は画面での時刻欄を採り、入力を維持したRustの作業コピーで同じ切替を接続する。[現行版の通常保存と独立RIFF読取](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g25-echo-clock-baseline.json) · [両版のWAVハッシュと境界](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g25-echo-range-audit.json)
