# クラシック入力欄とTransport Optionsの数値

`ProducerInsetTextEditor` に、文字、選択範囲、キャレットを既存のReskia描画へ渡す処理を接続した。クラシックのベベルは同じ部品の前面描画を使う。これまでOutput Statusの改名欄に個別に追加していた処理も、共通部品の生成時に行う。[共通の入力欄](../../apps/desktop/src/appearance/ProducerLook.cpp#L417) · [出力チャンネルの改名](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp#L21)

この部品はAlternate Tempo、Metronome、MIDI/Performance、Echo MIDI Input、Transitionのほか、Properties、Wave、PChannel、Timeline、ファイルやトラックを作成するフォームで使う。変更の影響箇所は `inset-sources.txt` に収録した。各フォームの入力内容と保存先は既存の処理を使い、比較と受入は画面ごとに記録する。

## 比較候補とTempo Track

arm64 Releaseの通常構成とReskia構成でCTest各159件成功。署名を確認したZIPのSHA-256は `0cbabefa580d0e0800216a4d8d10a3f215d7d97fb78952a5fede06dd6ae0081b`、展開した実行ファイルは `b18719fb5b5c341b2d09d7d944077bf309c4f1a2372e58950fa76131f4313e25`。ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。候補・ソース・入力のハッシュ、構築、操作と証拠は外部ディスクの `scratch/reskia-inset-input.dVQTPl/` にある。

`Count Study.pro` の `Six Eight.sgp` にはTempo Trackがない。変更前の展開候補で115%を確定すると、設定に倍率1.15が入り、再生中の実効テンポは100%と同じ120 BPMだった。変更後の候補でも再現した。再生の倍率を比較する素材として、`add-explicit-tempo.cpp` で `Six Eight.sgp` の作業コピーに0 tick・120 BPMのイベントを追加した。長さ18,432 tickと音符3件を維持し、Projectと他の素材は元のファイルと全バイト一致した。変更前の候補でも、この素材を使えば実効120 BPMと138 BPMを確認できた。[前回の再生設定比較](macos-reskia-transport-options-2026-11-29.md) · [速度を変えた先行受入](ui-fidelity-uif-04-87-2026-11-14.md)

## Alternate Tempoと再生

英語・1280 pt・Retina 2倍の同一AppKit窓で、Tempo Modifierを右クリックした。数値欄で115を全選択し、右矢印で選択を解除してキャレットを表示した。Escで閉じた後は100を保持した。開き直して114を入力し、上スピンで115にした後、Returnで確定した。設定ファイルの `TempoModifier` は倍率1.15・有効となり、別プロセスで115%を表示した。枠とアクセシビリティ上の矩形は両方式で一致し、選択時の入力欄4,320画素中243画素に差があった。

Tempo Trackを追加した素材を実機Core Audioで先頭から再生した。100%で120 BPM、115%で138 BPMとなり、別起動でも138 BPMを確認した。再生中のtickの進行は両方式で約1,535→1,766 tick/s。48 kHzでDLSの発音を観測し、レンダー期限超過・外部コールバック欠落は各0件だった。再生位置と音声フレーム数を別々に採取しているため、tick/sの計算はコールバック分の観測幅を含む。証拠は `candidate-{legacy,direct}/{edit,reopened}/` と `transport-verified.json`。変更前とTempo Trackのない素材の証拠も同じ集計に含む。

範囲WAVは譜面のテンポを使う既存仕様を照合した。0〜2,304 tickを書き出すと、100%と115%、JUCEとReskiaで作成した4本は全バイト一致した。48 kHz、ステレオ16-bit、72,000フレームで、SHA-256は `0633fdbfd39a6515e39e981c744466f08323918f8bbcc9f9fbfed34251c25c1b`。再生時の倍率を取り込まないオフライン書き出しの証拠は `offline-verified.json`。[範囲書き出しの処理](../../apps/desktop/src/Main.cpp#L12330)

同じ展開候補で、Bandの2件とS1、S2、S3、S4の埋め込み・外部、S5、S6の範囲WAVも両方式で再出力した。全18本が前回の基準と全バイト一致し、入力ハッシュを保持した。証拠は `integrated-audio/comparison.json`。[前回の比較基準](macos-reskia-alert-text-2026-11-29.md#styleplayerの専用入力欄)

## 共通部品を使う他のフォーム

| 入口 | 両描画方式の実機結果 |
| --- | --- |
| Metronome | 第1拍のVelocityを117から87へ変更し、Cancel後の再表示で117に戻った。 |
| MIDI/PerformanceとEcho MIDI Input | 発音上限を64から32へ変更した。Advancedの1行目で読み取り専用のチャンネル範囲が1–16から17–32へ移り、減算スピンが有効になった。子ダイアログを閉じると親の32を保持し、親のCancel後の再表示で64に戻った。 |
| Transition | Customの入力とスピンが無効な状態で表示とCancelを確認した。 |
| Create New File(s) | 既定名を使うときの名前欄の無効状態を表示した。既定名を解除し、`RasterName` を入力して選択できた。再度既定名を選ぶと名前欄は無効になり、Cancel後にProjectと子素材のハッシュを保持した。 |

各状態のAXの値、位置と有効状態は両方式で一致した。Reskiaの通常試行で入力欄の `Text editor content` をAppKitバッキングへの描画として観測し、同じ試行の暗黙のJUCE描画・合成は0件だった。画像、操作、状態とハッシュは `candidate-{legacy,direct}/edit/`、画素比較は `field-pixels.txt`。[共通数値欄](../../apps/desktop/src/appearance/TransportOptions.cpp#L291) · [新規ファイルの名前欄](../../apps/desktop/src/editors/NewFileDialog.cpp#L102)

部品のReskiaを有効にし、AppKitバッキングの切替を明示的に無効にした比較でも、同じ操作を照合した。入力文字をReskia画像に描き、JUCEが合成する経路が記録された。証拠は `candidate-hybrid/edit/`。

同じ展開候補でAppKitの描画面の作成を一度失敗させた。ログでJUCEへの切替1件と同一プロセスでのReskia復帰を確認した。復帰後のOutput StatusでF2からPChannel 5を開き、EscとReturnの後にフォーカスが戻り、再度F2で確定値 `Keyboard Probe` が出た。共通部品への移行後も改名入力欄のAppKitバッキングへのReskia描画を記録した。証拠は `recovery-events.txt` と前回の試験ディレクトリ内の `inset-candidate-recovery-direct/focus/`。[Output Statusの先行受入](macos-reskia-output-channel-name-scroll-2026-11-29.md)

次の比較用に、同じ候補で `Container ToolGraph Proof.pro` の `Showcase.cop` を開いた。編集画面の名前欄を `LayoutProbe` に変更してEscで戻し、参照行のPropertiesでAliasを `PendingAlias` と入力してCancelで戻した。入力ファイル5件のハッシュを保持した。名前欄とAlias欄はそれぞれの画面で生成する `juce::TextEditor` であり、今回の共通部品の対象とは別に部品単位の描画切替を追う。証拠は `next-container-candidate-direct/edit/`。[Containerの名前欄](../../apps/desktop/src/editors/ObjectGraphEditor.cpp#L302) · [参照のAlias欄](../../apps/desktop/src/editors/ObjectGraphEditor.cpp#L48)
