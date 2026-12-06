# ToolGraphとContainerのInfo入力

2026-11-30。`Velocity Order.tgp` と `Showcase.cop` のInfoで、Subject、Author、Copyright、Versionの4欄、InformationをSegmentと共通のAppKit入力へ接続した。ContainerのGUIDとFileは選択できる読み取り専用欄にした。長いFileパスの非編集中は先行候補と同じく末尾を表示し、選択・コピーには全パスを使う。既存の文書コマンド、整数範囲の検証、Undo／Redoは同じ入口を通る。ラベル、タブ、スクロールと文書フォームのpeerは共通部品の移行で追う。[Infoとフォーカスの接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [読み取り専用欄の描画](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm)

## 候補と素材

先行候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` と前回のEdit GUID候補 `1e622509…` を照合基準にした。試作 `9306487a880ab047f8723173f41a44047869112130d4559afff4bb11841dc700`（ZIP `917cc220e3bc94e2d33309c51ce78e0502983302ae9085b94f8b542ecd9c721e`）で入力とTabを比較し、`cdb9a2b275cdbf3eee9ed92ac0e0d0ffaa9367b2d3379658dc1809fddaa157e5`（ZIP `3ca367de0e9bb5a994c15ca678feb8c8b33a80a3fa37dcf2015a1d1afdabbf03`）で長いFileパスの末尾表示を加えた。この候補の比較構成で159 CTestが成功した。

候補 `0488d7e44f4c440817769a0f9683f35448fd75dc2f10859c7db7f0041ffea432` ではFile欄の白背景も揃えた。ad hoc署名arm64 ZIP `0cf9160a90fd2faac149b86ce8ec6f3bda815313aa786e01005cb60a8140dde8` を空の場所に展開し、署名と全160 CTest、比較構成の159 CTestを確認した。`ClassicTextInput_mac.mm.o` のコンパイル依存と未stripシンボルにJUCE参照は0件。この候補で変わる長いFileパスについて、表示・選択・コピーと診断PNGを再試験した。

`Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）を含む5ファイルを候補ごとに複製した。入力TGPは `ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`、COPは `3e916c025448bea2a7188d27f305ee31fcbf6d2ac0df06ba6859eaf88135c812`。英語1280 ptは設定 `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`、日本語900 ptは `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`。物理2×、AppKit窓、Reskia部品・エディター・外枠を有効化し、Core Audioの機器列挙を省く既存の診断条件を揃えた。[素材と候補の来歴](macos-juce-retirement-guid-file-details-2026-11-30.md#edit-guidの本文とボタン)

## 操作と保存

1. Treeで `Velocity Order.tgp` または `Showcase.cop` を開き、F11 → Infoへ入る。SubjectからTabとShift＋Tabを一巡する。ToolGraphはVersion 4 → Edit GUID → Information、ContainerはVersion 4 → GUID → Information → Fileへ進む。末尾に続くViewportを含め、先行と試作のフォーカス順を照合した。
2. Subjectを試し入力しEscで戻す。Subjectを入力してTabで確定し、AuthorとCopyrightをReturnで確定する。Versionを `2.43.7.65535` にする。InformationはReturnで改行し、Command＋Returnで確定する。文書へ戻ってUndo／Redoし、Command＋Sで保存して別プロセスで同じ値を読む。
3. Container InfoのGUIDとFileを選択してコピーし、読み取り専用欄で入力と削除を試す。Fileは表示の省略があっても、作業コピーのフルパスを取得できることを確認する。

日本語では試作のSubjectとInformationでKotoeriのひらがな入力、確定と入力ソースの復元を確認した。先行候補で同じ操作を試すとSubjectが空のまま、または `nihongo` になった。保存比較用の別コピーでは、先行候補へ同じ `にほんご` を直接入力した。試作のIME操作、先行での最初の試行、日英の保存比較をそれぞれ記録した。

| 保存した文書 | 英語 | 日本語 |
| --- | --- | --- |
| `Velocity Order.tgp` | `a9fd40fa5da087af9ad9de756afccba5e67f41429c91ba33d28426c8ba516e29` | `18a74ee633d184120244b7a4b6d723839dbc046d546d30ee03c2cafe4370dc5d` |
| `Showcase.cop` | `68be43d928fe75c1d4fff55e77b13b321e326a286788fa05837036fe3c968bae` | `5e92bae50a97ed56cdb936fc2e027c3253962f5dc4d6d4415f52c0395c7a3f8f` |

4条件すべてで先行と試作の保存文書が全バイト一致し、別起動で同じ値を読めた。RIFFを独立に検査し、Versionの2ワードを `0x0002002b` と `0x0007ffff`、各UTF-16LEのInfo値を照合した。変更対象以外のチャンクと、PROを含む4つの同梱ファイルは入力と一致した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `document-info-tests/` と候補別の3ディレクトリ。`run.zsh`、`edit.zsh`、`navigation.zsh` に操作、`comparison.json`、各作業コピーのAX・PNGと保存ハッシュに結果を残した。

## 配置と画素の照合

英語2×でSubjectの先行AX境界は `(972,221,300,24)` pt、試作は `(971,220,302,26)` pt。同じ中心をクリックできた。英語の両文書はTabとShift＋Tabの一巡を、日英はVersion 4からInformationまでの移動を照合した。両文書のSubjectの字形幅は英語163→168 px、日本語91→80 px。Subjectの20,250画素中、RGBが変わったのは英語2,043、日本語1,020画素。Informationの字形幅は英語111→114 px、日本語92→84 px。Informationの40,000画素中の差は英語1,691、日本語1,607画素。Versionの行は日英の両文書で21,840画素中1,425画素が変わった。値の入力・クリックと文字輪郭の差をAXおよび `pixels-{en,ja}-{container,toolgraph}.json` に記録した。

最終の白背景候補で、File欄に `Showcase.cop` まで見えること、コピーした内容が作業コピーのフルパスと一致すること、削除・入力を試しても値と保存データが変わらないことを確認した。FileからTabでViewportへ、Shift＋TabでFileとInformationへ戻った。英語2×の `--snapshot-properties` は820×764 px、SHA-256 `56463923e14256779cebd0d1ba737d70a1ec9db94413d14ea15f396b0379a1a9`。証拠は `candidate-en-container-tail/file-diagnostic/`。

日本語2×でもFileを再試験し、820×764 pxの診断PNGは `d97e233ca25a7f5dfe9e639971d1021a1f7e24e4788392c42832f8b4b6d83de0`。英語2×では浮動窓を325×228 ptへ縮め、SubjectからTabで下へ進むとFileまでスクロールしてコピーできた。狭幅の診断PNGは650×400 px、`3fb83c9f1a4bbc8c49ac66a888b9d85afa180fca2d71666a3430806d197e4acc`。同じ物理画面で英語1×でも末尾表示・コピーとTab往復を確認し、410×382 pxのPNG `d2865aa54939ee07a44d0dce8aebd072a743fc1ffc0cb8cc4bb71c5607da3016` を採取した。`file-diagnostic-{narrow,1x}/` と `file-final-1x-display.log` に画像・AXと2×への復元を記録した。

共用するSegmentのInfoは、同じ最終候補の日本語900 pt・2×で `Identity Proof.pro` のTargetを開き、InformationのIME、改行、Esc、Command＋Return、Undo／Redo、保存、別起動を再試験した。保存SGPは前回と同じ `849531e613f2b2e8cff85cefc525004a7daf27d9d35fb0fb9f9c33a091fc6989`。`segment-information-accepted-tests/candidate-ja-document-info-regression/` に通常操作を保存した。

## 次のBoundaryの比較起点

先行候補 `816576df…` で `Start Length Proof.pro`（`1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`）の作業コピーを日本語900 pt・2×で開いた。Segment1の子文書を閉じ、TreeのSegment1からF11 → 境界を開いた。開始マーカーはオフで有効、Alignの4択は無効、Cut Offは「打ち切り（セカンダリを再生成）」、Timingは「すぐに応答」の状態を採取した。通常画面PNG `5b96638b4c2f280d6e4d5941d60735f2e432c9d0c448b42f9ca7765de3db177f`、操作前後の3ファイルは同じハッシュ。証拠は `boundary-retirement-tests/reference-ja/baseline/`、次の操作は開始マーカーの切替と「準備時間の後」の押下。[先行する選択・保存の記録](macos-reskia-specialised-properties-2026-11-29.md#segment-lengthとboundaryの実機比較)
