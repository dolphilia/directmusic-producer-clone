# 展開候補でのToolGraphの割当と描画

署名済みarm64展開候補の実行ファイルSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。同じ候補の通常・Reskia Release各159件のCTestと、描画面の強制失敗からの復帰を引き継いだ。英語1280 pt・2倍のAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-toolgraph-integration.F3Ur21/`。[先行候補の構築と復帰試験](macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

## 文書名と割当

`Container ToolGraph Proof.pro` の別コピーでTreeから `Velocity Order.tgp` を開いた。入力ProjectのSHA-256は `6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`。文書名の仮入力を全選択して取り消し、別の名前 `Layout ToolGraph` を確定した。Undo／Redo後の保存と別起動を照合した。証拠は `candidate-toolgraph-{direct,legacy}/{edit,reopened}/` と `run.zsh`。[文書名の先行受入](macos-reskia-container-input-2026-11-29.md#toolgraphとscript-content)

別コピーのPChannel 1を選び、Add/Remove PChannelsで2を追加した。Cancelで元のグループに戻り、開き直してOKで確定するとグループは1–2になった。Velocity Tool 2の割当はOnを引き継ぐ。セルのクリックでOffとOnを往復した。Tool PropertiesでPChannelsを1へ変更する操作では、取消しでOnを維持し、開き直して1を確定すると同じセルがPartialになった。PartialをクリックするとOnに変わり、UndoでPartialに戻り、RedoでOnを復元した。両Toolを一時的に削除すると空の行列とPaletteからのドロップ案内が表示された。Undoで2列とPartialを復元した。別起動でPartialとTool PropertiesのPChannel 1を確認した。証拠は `states-toolgraph-{direct,legacy}/{edit,reopened}/`、手順は `run-states.zsh` と `toolgraph-states-actions.zsh`。

Off・Partial・Onのセルはそれぞれ10,384画素が両方式で一致した。空の行列の681,720画素ではドロップ案内の文字周辺に2,019画素の差があった。候補PChannelの数値欄では2,752画素のうち86画素、Tool Propertiesの選択された数値の欄では24,640画素のうち83画素に差があり、どちらも文字の周辺だった。実行ログでグループ・Palette・割当表の行とセル、PChannel一覧、Tool PropertiesのAppKitへの出力を確認した。画像の数値比較は `pixels/*.json`。[割当と再生の実機基準](reconstruction-gui-toolgraph-2026-11-12.md)

独立RIFF読取でグループがPChannel 1–2、PartialのTool 2の割当が1、Onの割当が1と2であることを確認した。文書名と割当の各保存段階は両方式で全バイト一致し、最終PartialのTGPはSHA-256 `8b41bee44aead002e683a472bf2f5f1faba1c5fe5c5396ed269757f866849672`。各段階は `verified-toolgraph.json`。

## 横スクロールと組み込み

別のコピーで8列追加した。割当表の水平スクロールバーのつまみを右端までドラッグし、10列目のAll PChannelsセルをOff、Onと操作した。つまみを左へ戻すと1列目が同じ位置に戻り、両方式の保存TGPは全バイト一致した。右端で操作したセルの10,384画素はOff・Onとも一致した。水平スクロールバーの53,352画素では最大6階調の差があった。証拠は `wide-toolgraph-{direct,legacy}/edit/` と `toolgraph-wide-actions.zsh`。

Partialを保存したToolGraphでAssign to Primaryを押し、Alias Arrangementの保存確認でYesを選んだ。48 kHzの実機コールバックで両方式とも発音し、採取時点までのDLSフレームはReskiaが22,528、JUCEが30,208だった。停止後のピーク、レンダー期限超過、外部コールバック欠落は0だった。保存SGPは全バイト一致し、組み込まれたToolGraphと別ファイルのToolGraphの設定は独立RIFF読取で一致した。別起動の0〜1,536 tickの範囲WAVは48 kHz・16-bitステレオ・48,000フレームで、両方式で全バイト一致した。SHA-256は `2b27df6272c85b9065b27f3fabd6e77166878eb16684462ec8a1d9e42fc939e5`。証拠は `assigned-toolgraph-{direct,legacy}/{edit,offline}/`、独立検査は `verify-toolgraph-integration.py`。

その保存済みProjectの別コピーを起動し、TreeのAlias Arrangementの子にあるToolGraphを開いた。割当表にPartialを表示した。続けて同じSegmentのEmbedded Libraryを開き、Split行を削除すると一覧が空になり、Removeが無効になった。Undoで行が戻った。両方式のAX出力は一致し、保存済みファイルのハッシュを保持した。証拠は `embedded-toolgraph-{direct,legacy}/edit/` と `toolgraph-embedded-actions.zsh`。

## Helpの目次の手動開閉

日本語1280 pt・2倍で `Count Study.pro` からF1を押し、目次のルートの開閉印をクリックした。両方式で可視行は21→1→21になり、開閉後のAX出力は一致した。開閉印を含む範囲1,120画素では差が最大1階調で、子の枝線を含む5,600画素は一致した。Command＋Wで元のSix Eightに戻り、Projectと素材のハッシュを維持した。HelpのAppKitバッキングへの出力を通常ログで確認した。証拠は `help-disclosure/ja-{reskia,juce}/edit/` と `help-disclosure/toggle-root.zsh`。[日英Helpの先行試験](macos-reskia-styleplayer-plugin-integration-2026-11-29.md#日英のhelp)

## Script Designerでの通常経路

`Script Audition Proof.pro` の入力SHA-256は `ead1ed65c105f12e4eb2d5e29aade2860f3e138e7bc7bfd432c50f5cc368f7e1`。Scene Controllerを開いてLogEarlyの右クリックメニューをEscで取り消すとCountは未初期化のままだった。開き直して下矢印とReturnで呼び出すと、素材の初期値7から8になり、Message Windowは `Track early 8` を表示した。両方式の取消し後とMessage WindowのAX出力は一致し、Projectと素材は入力ハッシュを維持した。通常ログでルーチンメニューとMessage Windowの行・背景のAppKitへの出力を確認した。証拠は `script-next/script-{reskia,juce}/popup/`。構文エラーの修正と編集の保存・別起動は後続の試験に引き継ぐ。[Script Designerの先行受入](macos-reskia-script-designer-2026-11-29.md)

## 候補別の通常描画

先行試験と合わせた40実行で描画名133種類を確認した。この範囲の通常時に観測した暗黙のJUCE描画・合成は0件だった。個々のログと描画先は `covered-routes.json` と `coverage.py`。アプリのソースに変更は加えていない。
