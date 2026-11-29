# ContainerとToolGraphの文字入力

Container編集画面の文書名、参照PropertiesのAliasとScript ContentのContent Identifier、ToolGraph編集画面の文書名を共通のReskia文字描画へ接続した。各欄の入力・選択・キャレットは従来のTextEditorが持つ状態を使用し、描画先のログで欄を個別に識別できるようにした。[Containerの文書名](../../apps/desktop/src/editors/ObjectGraphEditor.cpp#L303) · [AliasとContent Identifier](../../apps/desktop/src/editors/ObjectGraphEditor.cpp#L48) · [ToolGraphの文書名](../../apps/desktop/src/editors/ToolGraphEditor.cpp#L358)

## 比較候補

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。通常構成とReskia構成のarm64 ReleaseでCTest各159件成功。署名を検証したZIPのSHA-256は `472ce3dae6f8fa21e15052d745776fd662c35abfe6460fabfe85bd0b041f4e1f`、展開した実行ファイルは `541f5a7880f44a3001f617a5e78c3ab6c1806563063c3f76580c96b78e873d42`。外部ディスクの `scratch/reskia-container-input.SFj9pn/` に `candidate.sha256`、ビルド・実行ログ、AX、画面、素材と保存値の証拠を置いた。[前回の展開候補](macos-reskia-inset-input-2026-11-29.md)

## Containerの文書名とAlias

英語・1280 pt・Retina 2倍で `Container ToolGraph Proof.pro` の別コピーを両方式で開いた。`Showcase.cop` の文書名欄で仮入力を全選択してEscで取り消し、開いたまま別の文字列 `Layout Container` をReturnで確定した。初期の `Showcase`、確定値、Undo、Redoを画面と保存したRIFFで照合した。

Startの参照Propertiesで仮入力の選択とCancelを確認し、開き直して `CueLayout` をOKで確定した。UndoでStart、RedoでCueLayoutが戻った。別プロセスで文書名とAliasを読み戻し、参照行のPlay Aliasで元のAlias Arrangementを試聴した。参照先GUIDとファイル名、外部参照の指定、埋め込み項目は保存後も一致した。

選択中の背景、クリック位置、AX座標と入力値は両方式で一致した。名前欄の選択時に69,888画素中799画素、Alias欄の選択時に28,700画素中942画素が異なり、文字の輪郭に差を確認した。画像とAXは `candidate-container-{legacy,direct}/`、比較は `container-pixels.txt`。

別プロセスでのPlay AliasはMacのスピーカーを48 kHzで使った。両方式でDLSとSecondaryの出力をそれぞれ48,000フレーム観測し、外部コールバック欠落とレンダー期限超過は各0件だった。保存した範囲WAVとは別に `reopened/audio-playing.json` に記録した。[先行のContainerと試聴](macos-reskia-container-toolgraph-2026-11-29.md#container)

未編集のProject、Container編集後、ToolGraph編集後から0〜1,536 tickを両方式で書き出した。48 kHz・ステレオ16-bit・48,000フレームの非無音WAV6本は全バイト一致した。同じ候補でBandの2件とS1、S2、S3、S4の埋め込み・外部、S5、S6の範囲WAVも両方式で再出力し、18本が前回の基準と全バイト一致した。証拠は `offline-verified.json` と `integrated-audio/comparison.json`。[前回の範囲WAV](macos-reskia-inset-input-2026-11-29.md#alternate-tempoと再生)

## ToolGraphとScript Content

独立した `Velocity Order.tgp` の名前欄で仮入力を選択し、Escで取り消してから `Layout ToolGraph` をReturnで確定した。Undo、Redo、保存、別プロセスの再表示で両方式の値が一致した。両文書の保存ファイルはステップごとに全バイト一致し、Undoで戻した初期ファイルも入力と全バイト一致した。Projectの差分を子文書の名前・更新時刻・サイズに限定でき、その他の入力ファイルは変更がなかった。ハッシュとRIFFの読み出しは `verify-edit.cpp`、`verify-project.py`、`verified-riff.txt`。[ToolGraphの先行受入](macos-reskia-container-toolgraph-2026-11-29.md#toolgraph)

`Script Audition Proof.pro` のScene ControllerでContainerを開き、Sceneの参照Propertiesを表示した。読み取り専用のContent Identifierで `Scene` を選択でき、文字を入力しても同じ値を保持した。両方式で位置・範囲とCancel後の入力ファイル5件の一致を確認した。証拠は `candidate-script-{legacy,direct}/edit/`。[Script Contentの先行受入](reconstruction-gui-container-2026-11-12.md)

ToolGraphの文書名欄は選択時の80,100画素中799画素が変化し、AXの位置と選択・確定値は一致した。Container名、参照Alias、ToolGraph名、Script Content Identifierの各欄について、通常試行のログにReskiaのAppKitバッキングへの描画があり、観測した暗黙のJUCE描画・合成は0件だった。証拠は `graph-pixels.txt` と `normal-routes.txt`。

部品だけReskiaにした比較では、読み取り専用のContent Identifierで選択と取消しを再確認した。実行ログにはReskia画像をJUCEで合成したことが記録された。証拠は `candidate-script-hybrid/edit/`。

## 描画面の復帰と次の比較

同じ展開候補でAppKitの描画面作成を一度だけ失敗させた。JUCEへの切替を1件記録し、同一起動中にReskiaへ復帰した。その後ToolGraphの文書名を入力して確定・Undo／Redo・保存し、別プロセスで同じ値を復元した。通常試行と同じ保存ファイルが得られ、入力欄はAppKitバッキングへReskiaで描画された。証拠は `recovery-events.txt` と `recovery-graph-direct/{edit,reopened}/`。

次はWave Track編集画面のVariation Lockを比較する。最新候補で `BandProject.pro` のTreeから `Band Host` を展開し、`Wave Track 5` をダブルクリックした。初期値0、17の仮入力、Esc後の0を確認し、入力ファイル5件のハッシュを保持した。証拠は `next-wave-candidate-direct/edit/`。[Variation Lockの先行受入](reconstruction-r4-wave-auto-variations-2026-11-11.md)
