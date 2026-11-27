# G-26 EchoのClocktimeとReference曲線

2026-11-28。WGUI-16-05の `Display` Projectを複製し、120 BPM、PChannel 11のWave、埋め込みAudioPathとEcho1:WetDryMixを使用した。入力SGPのSHA-256は `21c24e36caae69a72999dd4d78a6a524757d89c6076dc1e9614500a346b7004e`。現行C++版は `a4788270edaf7f785452203846cf51dbb68d2f4c` と記録済みの共用Core MIDI差分に対応するmacOS arm64 Releaseで、実行ファイルのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。両版で同じ相対構成の独立したProjectコピーを使った。[現行版の基準とソース差分](rust-reconstruction-midi-teardown-2026-11-28.md) · [ケースの作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g26-work-path.txt)

## 通常画面と保存

現行版ではEcho行ヘッダーの右クリックからProperties → Flagsを開き、Enable PlayをオンのままUse Clocktimeをオフにした。保存SGP `780aa9bc02e0b6bf7ac2e5a46c68a0efdcf16833e8a8a0834479f1bf539852b9` は `trkx` の1ビットだけが変わった。別の時計オンのコピーで曲線本体の右クリック → Propertiesを開くと、開始390 ms、終了963 ms、長さ572 ms、78→77のLinearが表示された。終了欄に900 msを入力し、終了値64とSineに変えると、表示は終了899 ms、長さ509 msになった。保存した第2曲線は開始600、終了1,382、78→64、Sine、Stored Value。第1曲線とReference GUIDを保持した。[Flagsの独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g25-echo-clock-baseline.json) · [現行版の曲線レコード](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g26-current-curve-audit.json)

Rust版は右クリックのTrack Propertiesから共通のチェックボックスで両フラグを編集し、現行版の `setTrackFlag` と文書履歴をC ABI経由で使う。曲線の表示・選択とCurve PropertiesをReference形式にも接続した。横TimelineのClocktimeでは共用テンポマップでミリ秒を表示・変換し、時刻の丸めで無変更の入力が保存値を変えないようにした。Clocktimeオフの曲線フォームは既存のRustフォームと同じtick欄を使う。現行版の分・秒・ミリ秒の個別スピン欄と、細いレーンでのEcho名の表示は追加照合へ引き継ぐ。[Rustの画面](../../apps/rust-prototype/src/gui/parameters.rs) · [共用編集・時刻変換への接続](../../apps/rust-prototype/bridge.cpp)

Retina 2倍・900 ptのGPUで、Use Clocktimeの切替、Undo／Redo、Enable Playの保持、曲線の時刻・値・Sine、Flip Verticalのプレビュー値と取消しを確認した。オフのSGPも、編集したSineのSGP `a762410f2b81da4f8959332910c4833c895791d89393ec5af99e2e6f82fd3445` も、通常保存した現行版と全バイト一致した。Project引数なしのCPU別起動では899 ms・509 ms・78→64・Sineを復元し、オフの保存コピーを開き直すとEnable Playオンと600〜1,480 tickを確認した。[独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g26-accepted-audit.json)

## 演奏と配布候補

オフとSine編集後を通常のFile → Export Audioで0〜2,248 tick、48 kHz・16-bit stereoに書き出した。どちらも現行版と全バイト一致した。通常の演奏収録はCPU＋JUCEの900 pt、GPU＋JUCEとGPU＋CPALの1280 ptで、同じ内蔵出力48 kHz／512 framesを使用した。いずれも2,248 tick、1.46327秒で自然終了し、Wave 70,235 frames、処理期限超過・外部コールバック欠落・ストリーム欠落は0。録音の先頭無音をそろえた70,000 framesは、現行版の通常演奏と範囲WAVにバイト一致した。PCMのSHA-256は `7f0a6dcb033120f3b137ce21951904f52f4a1a602689fd1140f91bc542bc770f`。音響録音・聴取と物理機器の確認はGの統合試験に引き継ぐ。[収録と範囲WAVの照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g26-accepted-audit.json)

macOS 15.8.3（24H241）で固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd` を使い、クリーン構成したarm64 ReleaseでCTest 158件、Rust 8件、S2〜S6の範囲WAV 6本、Echoの既存6条件を確認した。Echoの境界は現行版と同じ28,800／52,800／18,750 frames。ZIPのSHA-256は `1285a1e726127109d91e72c89957e15fe2ce8257825c77049494304b825d5e7a`、Rust実行ファイルは `c5daaba786f0a88a859bc2cd60b1f958c11f3510caf2074b1f61a33f12b5e99a`、ブリッジは `b3906e328051d44e40b2eb5db13ae9b656ddb48df692d420a38dd745bed77cad`。展開した候補を実機試験に使い、CT2000X8への複製後に333件のファイル・リンク照合と厳格な署名検証を行った。[候補とテストログの索引](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g26-work-path.txt) · [長期保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g26-archive-path.txt)

Clocktimeの切替、Reference曲線の単独編集と別起動後の再演奏を受け入れた。現行PropertiesのGroup Assignment・Objectタブ、曲線フォームの個別スピン、横Timelineと縦Timelineでの時間表示差は残る。[操作と入力条件](wgui-16-05-2026-11-21.md#選択編集保存)

## G-27 離れた曲線の現行版比較基準

WGUI-16-05の `Gestures` からA・B・Cの3曲線を含む `Case.pro` を両版用に複製した。同じ現行arm64 Releaseを1280 pt・Retina 2倍で開き、Timelineを2段拡大した。Cの下端をクリックし、CommandでAの下端を追加するとAとCは赤、Bは青になった。Aの本体を右へ28 px、上へ14 pxドラッグして保存した。独立RIFF検査でAとCの開始・終了がともに268 tick移動し、端点の値が8.75増え、BとReference GUIDを保持した。Undo後は入力 `b408173d…` と、Redo後は移動後 `7146f328…` とSGP全体が一致した。0〜2,248 tickの移動後の範囲WAVは現行版とG-26のRust再生経路で一致し、SHA-256は `4e26901e2779808927406e6a6c21f744aa01dd8178cfe61824c5d6c503966012`。[入力と移動後の曲線レコード](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-current-disjoint-move.json) · [比較コピーとWAV](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-work-path.txt)

### Rust版の操作と保存

展開したarm64 Releaseで、Retina 2倍・1280 ptのGPUと900 ptのCPUを使った。Feedbackを上、Wet/Dry Mixを下に並べ、狭幅でも両方の名前を表示した。選択済みの曲線を赤、ほかを青で表示し、Shiftを押したまま空白をクリックすると選択を保持した。同じ倍率のGPUでAとCをCommandで選び、現行版と同じドラッグで両曲線を268 tick・8.75移動した。通常保存したSGPは現行版と全バイト一致し、Undoで入力、Redoで移動後のSGPへ戻った。

900 ptのCPUでは、右上端点をレーンの右や下に離すと操作が取り消され、Undo履歴は増えなかった。範囲内の22 px右、16 px上へ離すとAの終了が420から630 tick、値が62から72.00000762939453へ変わった。現行版と同じ浮動小数点の座標変換順に揃え、SGPが全バイト一致した。Draw CurveをEscで取り消してからドラッグしても入力を保持した。再度Draw Curveを選び、576〜1,152 tick、13.75→71.25のSineを追加して現行版と同じSGPを得た。通常のFile → Export Audioで書き出した0〜2,248 tickの48 kHz・16-bit stereoは、移動、端点、新規Sineの3件とも現行版と全バイト一致した。[3件のSGP・範囲WAVのSHA-256](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-accepted-audit.json)

複製は候補のブリッジをC ABIから呼び、変位ゼロで保存が変わらず、移動したA・Cが元の位置に残り、元のC・Aが選択順で末尾へ追加され、Bを保持することを照合した。Undo／Redo各1回で保存が元と複製後に戻った。Commandを保持した実機ドラッグは、操作ツールでキー保持とドラッグの同時入力が成立せず、通常移動として届いた。試験コピーはUndoで復元した。修飾付きドラッグと解放前のプレビューの画面照合を引き継ぐ。[複製の独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-duplication-audit.json)

### 再演奏と配布候補

Project引数なしの別起動で移動済みのProjectを復元し、AのPropertiesに257／447 ms、28.75→70.75を確認した。内蔵出力のJUCE 48 kHz／512 framesで通常のPlay From Startを収録した。Rust版は1.46327秒で自然終了し、Wave生成70,235 frames、処理期限超過・外部コールバック欠落・ストリーム欠落は0だった。アプリ内収録の先頭無音をそろえた70,000 framesは、現行版の演奏収録と範囲WAVのPCMに一致した。音響録音・聴取と物理機器は統合試験へ引き継ぐ。[演奏収録とPCMのSHA-256](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-accepted-audit.json)

現行版は `a4788270edaf7f785452203846cf51dbb68d2f4c` にG-14の `modules/engine/src/midi_devices.cpp` の差分を含み、実行ファイルSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。クリーン構成したarm64 Rust候補でCTest 158件、Rust 8件、S2〜S6の範囲WAV 6本、Echoの既存6条件を確認した。最終候補のSHA-256はZIP `05f38fea6945e56c037e4a8d5d5cb2166c460fdd319412eed67e493d1ef3ccb4`、Rust実行ファイル `a9ab8ac574aed882dff759186df93abb08465176220d636714f64f32263a5acf`、ブリッジ `c58b464c9f16cd593f679e9a723a423cc98db76aeea67ad244fd6dafae3e5fc6`。展開バンドルを実機試験に使い、CT2000X8へ345件のファイル・リンクの照合一覧とともに保管し、保管先の厳格な署名検証も通した。[採取時の作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-work-path.txt) · [長期保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g27-archive-path.txt)

## G-28 Echo曲線の初期値と評価順

WGUI-16-06の19条件を、素材の相対配置を保持した別々のProjectコピーで再実行した。現行Mac版の製品ソース差分がG-27と同一であると確認し、同じC++版とG-27の展開済みRust版を使った。48 kHz・16-bit stereo、0〜2,248 tickの範囲WAVは各70,237 framesで、両版と先行試験のWAVが19条件すべて一致した。先行値10／82のStart From Currentオンとオフの差は33,792 frame、同時刻に開始する2レコードの順による差は25,344 frame、重なりのSineからLinearへの変化は19,248 frameから現れた。逆順入力と通常順、旧形式Enable Playオフと読込時オンの対照は一致し、現行形式のオフでは出力が変わった。[全入力・出力のSHA-256と境界](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-range-baseline.json) · [独立照合スクリプト](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/verify-g28-range.py)

最新現行版の1280 pt・Retina 2倍で、Mixedの右曲線を選んでCommand+Aを押し、F11からCurve(s)を開いた。Start From Currentが混在、Neutral Valueと端点欄が無効、Flip Verticalが有効だった。一括反転のSGPは80→40、35→65で開始フラグ `0／1` を保持した。再反転してから混在のチェックを1回押すと `0／0`、次の1回で `1／1` になった。3つの通常保存はWGUI-16-06の対応SGPと全バイト一致した。[反転SGP](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-native-flipped.sgp) · [一括オフSGP](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-native-all-off.sgp) · [一括オンSGP](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-native-all-on.sgp) · [採取時の作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-work-path.txt)

Rust版ではTimelineのCommand+AとF11をEchoのレーン選択に接続した。既存のCurve Propertiesに共通チェックボックスの混在表示を加え、AccessKitに混在状態を渡した。グループでは共通値を表示し、異なる端点を無効欄で表示した。反転とフラグ変更はC ABI経由で現行版と同じ書式編集を使い、各操作を履歴1件にまとめた。1280 ptのGPUで一括反転・全オフ・全オン、Undo／Redoを通常保存し、5件が対応する現行版のSGPと全バイト一致した。単独Linearでは41.250への入力をEscで取り消すと0へ戻り、開始値0と終了値90を保持したままチェックを付けて確定したSGPが現行版と一致した。[グループと履歴の照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-gui-audit.json) · [単独保存](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-rust-single-on.sgp)

900 ptのCPUでは、一定値の2曲線が同じ位置の細い縦線として表示された。縦線の上下と持続区間をクリックしても選択は付かず、右クリックのCurve Propertiesで端点とFlip Verticalが無効だった。保存物は入力と一致した。旧形式のEnable Playオフは、通常起動後にTrack Propertiesでオンと表示され、明示保存前のファイルは旧入力を保持した。明示保存後は現行版の `trkx=0x50` のSGPに全バイト一致した。[一定値の保存物](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-rust-flat.sgp) · [旧形式の読込直後](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-legacy-before-save.sgp) · [明示保存後](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-legacy-explicit-save.sgp)

全オンの作業状態をProject引数なしの900 pt・CPU別起動で復元し、左曲線の20→60とチェックのオンを確認した。通常のPlayをJUCE 48 kHz／512 framesでアプリ内収録し、2,248 tick、1.46327秒で自然終了した。Wave生成70,235 frames、処理期限超過・外部コールバック欠落・ストリーム欠落は0。先頭無音をそろえた収録の70,000 framesは、両版で一致した全オンの範囲WAVのPCMとも一致した。現行版と展開候補の診断書き出しで、WGUI-16-06の19条件とS2〜S6の範囲WAV 6本を再確認した。[実演奏と範囲WAVの照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-gui-audit.json) · [19条件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-range-candidate.json) · [S2〜S6の範囲WAV](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-s2-s6-regression.json)

クリーン構成のarm64 ReleaseでCTest 158件、Rust 8件を確認した。配布試験候補のSHA-256はZIP `17918e1d8b2a924f6eb2d7248deaafbd878dd487bc5a62471c028595b520d0aa`、Rust実行ファイル `a2cd6822b1f30cdc8178e268e625457eff2b580b5d9739829d0750422d6cb8fc`、ブリッジ `eb1fba8ebe5a1460f456ccf792838fcdef925c8990624d36b14733404f9c9792`。CT2000X8へ展開候補と証拠を複製し、453件と署名を照合した。今回の判定はWGUI-16-06の曲線操作、旧形式、共有再生が対象。現行版の浮動Curve(s)の項目別スピン、曲線フォームを開いたままの保存や履歴、音響録音・聴取と物理機器の統合確認を引き継ぐ。[候補とテストログの保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g28-archive-path.txt)

## G-29 Parameter Controlトラックのプロパティ

G-28と同じ現行Releaseで、WGUI-16-06の `Both` を別に複製して開いた。Echo1:WetDryMixの行見出しを右クリックし、PropertiesのTrack Group Assignmentで1を2へ変更した。Objectは `Echo1` と `PChannels: 11`、FlagsはEnable PlayとUse Clocktimeがオンだった。Command+Sの保存では `trkh` のグループマスクの1バイトだけが1から2へ変わり、`trkx=0x50` と曲線を保持した。グループ2のProjectを両版で別に開き、0〜2,248 tickの48 kHz範囲WAVが現行版のグループ1とも全バイト一致した。[グループの独立照合とWAV](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-native-group-audit.json) · [現行版の保存SGP](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-native-group-2.sgp) · [作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-work-path.txt)

Rustの行見出しからTrack Propertiesを開き、Track Group Assignment・Flags・Objectの各タブを確認した。グループは共通プルダウンとスクロールバーで選び、C ABI経由で現行版と同じ `setTrackGroups` を使う。Objectでは文書の埋め込みAudioPathから対象を解決して `Echo1` と `11` を読み取り専用で表示した。FlagsのEnable PlayとUse Clocktimeは編集でき、現行版で無効の項目は無効のまま表示した。現行版は浮動Propertiesを使い、Rust版は既存のアプリ内プロパティ画面を使う。Rust版では画面を開いたままCommand+SとCommand+Z／Shift+Command+Zを確認した。

Retina 2倍・1280 ptのGPUでグループ1→2を保存すると現行版のSGPに全バイト一致し、UndoとRedoの保存物はそれぞれ入力とグループ2のSGPに一致した。つまみを末尾まで動かすと21〜32が表示され、Escで閉じると2を保持した。F4／End／Returnで32を選んだ保存では `trkh` の2バイトだけが変わり、グループマスクは `0x80000000` だった。Undoで2へ戻した後、Enable Playだけをオフにすると `trkx` の該当1バイトだけが `0x50` から `0x40` へ変わり、Undoで復元した。[7件の保存物と比較結果](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-gui-audit.json)

Project引数なしの別起動を900 pt・CPUで行い、グループ2、Echo1とPChannel 11を復元した。通常のPlayをJUCE 48 kHz／512 framesで収録したところ、2,248 tick、1.46327秒で自然終了し、Wave生成70,235 frames、処理期限超過・外部コールバック欠落・ストリーム欠落は0だった。先頭無音をそろえた70,000 framesが、現行版と展開候補で一致した範囲WAVのPCMと全サンプル一致した。ここで取得した音声はアプリ内収録。音響録音・聴取と物理機器は統合試験に引き継ぐ。[範囲WAV・収録のSHA-256と測定値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-gui-audit.json)

クリーン構成のarm64 ReleaseでCTest 158件、Rust 8件、WGUI-16-06の範囲WAV 19件、S2〜S6の範囲WAV 6件を確認した。ZIPのSHA-256は `88eedd1a0bab1c870bb07bf0c8dc744691b0ae8b05c587b35c467e88e24abe43`、Rust実行ファイルは `67a1fd6a18d317877132159b04ced17185b3dd1393cebc9d81f1a5e890032e5c`、ブリッジは `2746571bf174ca220c69b93b20c5a6908e6e5e957b6ec6695c882590b8a44dd3`。展開した候補で実機試験を行い、CT2000X8に複製した217件と厳格な署名を照合した。今回の受入は横型TimelineのTrack Propertiesと入力 `Both` の操作・保存・復元・再演奏に対応する。[候補とログの保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-archive-path.txt) · [19条件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-range-regression.json) · [S2〜S6の6件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g29-s2-s6-regression.json)

## G-30 縦型Echoの時刻編集と再演奏

G-29と同じ現行ReleaseにWGUI-16-05の `Display` を開き、1280 pt・Retina 2倍でVerticalをオンにした。左から小節ルーラー、Wave a、Wave b、Echo1:Feedback、Echo1:WetDryMixが並び、下から上へ時刻が進む。WetDryMixの中央区間を右クリックし、PropertiesのCurve(s)で開始600 ms、終了1,480 ms、長さ880 ms、Linearの78→77を確認した。縦型のReference＋Use Clocktimeでは保存値をミリ秒で表示する。G-26で採った横型の同じ入力の表示は開始390 ms、終了963 msだった。

縦型のEnd Time Msに400を入力して確定・保存すると、表示は終了1,400 ms、長さ800 msになった。SGPは第2曲線の終了だけが1,480から1,400に変わり、第1曲線、78→77、Reference GUIDと `trkx=0x50` を保持した。編集済みProjectの0〜2,248 tickを両版で書き出し、48 kHz範囲WAVが一致した。[時刻とWAVの独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-native-vertical-audit.json) · [現行版の保存SGP](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-native-1400ms.sgp) · [作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-work-path.txt)

Rustの縦型Timelineに、トラック順に並ぶEchoの列と上向きの時刻軸を接続した。曲線の位置には共用C++のテンポマップを使い、列見出しにグループ、PChannel、オブジェクトとパラメーターを表示した。1280 pt・Retina 2倍のGPUで、Waveの2列に続く `1: 11: Echo1:Feedback` と `1: 11: Echo1:WetDryMix` の見出し、曲線の選択、右クリックのCurve Propertiesを確認した。縦型の開始・終了・長さには共通の分・秒・ミリ秒入力とスピンを使い、Gridは無効表示にした。終了のスピンで480→481 ms、長さ880→881 msと連動し、戻してから400を入力し、OKで確定した。横型に切り替えると開始390 ms、終了911 ms、長さ520 msと表示された。編集・Undo・Redoの3保存は、順に現行版の編集・元入力・現行版の編集SGPと全バイト一致した。現行版の浮動Curve(s)での即時適用と、開いたままの履歴操作は後続の比較対象に残る。[保存物とWAVの独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-gui-audit.json)

展開候補をProject引数なしで別起動し、900 pt・Retina 2倍のCPU描画で縦型表示と開始600 ms、終了1,400 ms、長さ800 ms、78→77を復元した。PlayとWAV Captureで収録したJUCE 48 kHz／512 framesの演奏は2,248 tick、1.46327秒で自然終了した。Wave生成は70,235 frames。処理期限超過、外部コールバック欠落、ストリーム欠落は各0だった。先頭無音をそろえた収録70,000 framesのステレオPCMは、両版で一致した範囲WAVと全サンプル一致した。音響録音・聴取、物理機器は統合確認に引き継ぐ。[再演奏の測定値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-gui-audit.json)

比較用C++版は `a4788270edaf7f785452203846cf51dbb68d2f4c` のmacOS arm64 Releaseに既存の `modules/engine/src/midi_devices.cpp` 差分を含み、現作業ツリーの製品側差分と照合した。実行ファイルのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`、JUCEは `d60b7a78030661574a615b586d9325ba7a7fa7dd`。Rustはクリーン構成のarm64 ReleaseでCTest 158件、Rust 8件を確認した。展開候補でWGUI-16-06の範囲WAV 19件とS2〜S6の範囲WAV 6件が現行版と一致した。候補のSHA-256はZIP `2403b8a65acdf4e12b7fcbdac6eae1837a0e187403e5c84eb1c7c5e107d5f598`、実行ファイル `51e2caced6667a85440395e30f34af1e5f7948f5965655df0548d931b511141c`、ブリッジ `5e3a655dda6b8922a992f6f5e6761e193782a1e97e23f3213b2108fd09fabaa4`。CT2000X8への複製後に344件とRustの厳格な署名を照合した。C++比較バンドルは採取時からリソースが未署名で、保管前後のバイト照合で同一性を確認した。[候補と証拠の保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-archive-path.txt) · [19条件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-range-regression.json) · [S2〜S6の6件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g30-s2-s6-regression.json)

今回の受入範囲は縦型の列・選択と時刻フォーム、横型表示の回帰、保存・履歴・別起動・再演奏。縦型ドラッグの初回試行では `gui/native-drag` のC++保存値が変わらなかった。次は独立したProjectコピーで、フレーム内に収まる曲線を使い、描画・本体・両端のドラッグについて、保存値を変える現行版の操作を確定してからRustの履歴と保存値を比較する。

## G-31 縦型Echoのドラッグ比較

G-30と同じ現行C++版とRust展開候補を使い、終了1,400 msのSGPと参照素材を両版の独立したProjectへ複製した。1280 pt・Retina 2倍でWetDryMixの第2曲線の終了端を時刻方向に動かさず、値方向へ右12 pt動かした。開始600 msと終了1,400 ms、開始値78を保持し、終了値だけが77から87.3448257446289へ変わった。Rustは1件のUndoで入力、Redoで変更値へ戻った。通常の保存は入力と対応する現行版のSGPに全バイト一致し、第1曲線、Linear、`trkx=0x50` を保持した。[両版の保存値とハッシュ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-end-audit.json)

変更後の0〜2,248 tickの診断範囲WAVは両版で全バイト一致した。48 kHz・16-bit stereoの70,237 framesで、移動前のWAVとの差は28,816 frameから現れた。C++比較版への座標入力は同名の起動コピーがある状態でウィンドウを特定できなかった。実行ファイルのバイトを維持し、起動用コピーのバンドル識別子を分けて再試験した。終了端と履歴は確認済み。次は同じ作業領域で、第2曲線の開始端と本体を動かし、Snapと時刻・値の組合せを比較する。空のFeedback列のDraw Curveと浮動Curve(s)を開いたままの適用・履歴も続ける。[作業領域](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-work-path.txt)

同じ1280 pt・Retina 2倍で開始端を左12 pt・上23 pt動かすと、WetDryMixは開始750 ms・開始値67.655174になった。終了1,400 msと終了値87.344826を保持した。本体を左12 pt・下38 pt動かすと375〜1,025 ms、57.310349→77になり、長さ650 msを保持した。Feedback列では右クリックからDraw Curveを選び、開始250 ms・終了750 ms、24.137930→74.137932のSineを1本追加した。値軸の位置は各版の列の内側を基準に揃えた。RustではEscで描画を解除してからドラッグしても文書が未編集のままで、再度Draw Curveを選ぶと追加できた。3ケースの通常保存は両版で全バイト一致した。[SGPとWAVの独立照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-gesture-audit.json)

現行版の曲線メニューにあるSnap ToをRustの共通サブメニューに接続した。縦型描画開始時はSnap位置を採り、ドラッグ更新ではOptionでSnapを一時解除する現行ソースの扱いに揃えた。実機では右クリックのSnap Toを展開してGridからNoneを選び、上へ7 ptドラッグした。両版ともWetDryMixを432〜1,082 msに移し、値と長さを保持した。4ケースの48 kHz・16-bit stereoの診断範囲WAVは、保存した各Projectから0〜2,248 tickを書き出し、両版それぞれで全バイト一致した。Optionを押したままの実機ドラッグは追試に引き継ぐ。[ケース別の確定値・出力ハッシュ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-gesture-audit.json)

Snapを追加した同じ展開候補をProject引数なしの900 pt・Retina 2倍・CPU描画で起動し、縦型表示、Snap None、開始432 ms、終了1,082 ms、長さ650 msを復元した。通常のPlayとWAV Captureを使い、JUCE 48 kHz／512 framesで先頭無音を整列した70,000 framesを現行版の範囲WAVと全サンプル照合した。Wave生成70,235 frames、処理期限超過・外部コールバック欠落・ストリーム欠落は0だった。Transportは2,248 tickと1.46327秒に到達し、再生中表示が続いたためStopで収録を確定した。残響の収録ピークは整列後21秒台から16-bit PCMの0となった。自然停止表示と現行版の残響終了の比較は追試とする。[収録と残響ピークの測定](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-gesture-audit.json)

G-30のarm64 Release構成でRust展開候補を更新し、CTest 158件、Rust 8件、現行版と対応するWGUI-16-06の範囲WAV 19件、S2〜S6の範囲WAV 6件を照合した。候補のSHA-256はZIP `bf4fdc28fe6d2a08297e779bc160bab1ec0f623706aa7420f206ae36a96d0b3c`、実行ファイル `6c60e17d8cf5d4c1d0ea2a3db80f46eec7544d03982a762f5337ebbd027fdee7`、ブリッジ `5e3a655dda6b8922a992f6f5e6761e193782a1e97e23f3213b2108fd09fabaa4`。CT2000X8に複製した273件と展開候補の厳格な署名を照合した。[候補・入出力・ログの保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-archive-path.txt) · [Echoの19条件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-echo-regression.json) · [S2〜S6の6件](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-s2-s6-regression.json)

## G-32 浮動Curve(s)の比較基準

G-31のFeedback描画済みProjectを現行版で開き、曲線上の右クリックからPropertiesを表示した。浮動画面のEnd Valueは `74.138` と表示され、Increase End Valueで `74.139` を即時適用した。画面を開いたままCommand+Sで保存し、RIFF上の終了値が `74.13899993896484` になった。浮動画面にフォーカスを置いたままのCommand+Z／Shift+Command+Zでは画面の値が変わらなかった。次はパネルを開いたままTimelineまたはEditメニューから履歴を操作し、表示と保存が追従する条件を確認する。Rustには既存の確定型Curve Propertiesと時刻スピンがある。値スピンと即時適用、パネルを開いたままの編集履歴をこの基準に接続する。[現行版の値スピン後SGP](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g31-native-floating-end-spin.sgp)
