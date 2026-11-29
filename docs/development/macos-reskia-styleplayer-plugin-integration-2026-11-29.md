# 展開候補でのStylePlayer・プラグイン・Help・Containerの統合試験

前回と同じ署名済みarm64展開候補を使用した。実行ファイルのSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。同じ候補でのRelease CTest各159件と描画面の強制失敗・復帰の結果を引き継いだ。英語1280 pt・2倍のAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-styleplayer-integration.HjfOBf/`。[候補と強制失敗・復帰の先行結果](macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

## StylePlayerの入力・メニュー・試聴

`StylePlayer Proof.pro` の別コピーを開き、Add-InsからStylePlayerを表示した。入力ProjectのSHA-256は `be606cecd0026c9bf5cd7f6e54f8a76ac9dfdf67a5a1980c26eaec138fdd472a`。名前を `ClassicStyle`、長さを0、Seedを12345にしてComposeを押すと、両方式で長さ1〜1024小節を求める同じ警告が表示された。長さを4、Motif Start Measureを3に設定した。名前・入力・警告の表示、Motif Start Measureの選択範囲、無効だったStop Previewの有効化を確認した。

別の実行でSeedの4を選択し、右矢印でキャレットへ戻した。Variationの一覧は両方式で同じ矩形と行配置だった。EscでAutoを維持し、開き直してVariation 2を選択すると同じ値を表示した。StylePlayer MenuからAbout StylePlayerを開き、OKで戻ると編集中のSeedを保持した。常設画面から独立したVariation一覧、StylePlayer MenuとAboutのAppKitへの出力を通常ログで照合した。

Seed入力欄の19,536画素では、選択中に477、キャレット表示時に474画素が異なった。差は文字とその周辺にあり、右側の枠を含む10,824画素は一致した。Variationのハイライト行の17,760画素では文字の周辺に684画素の差があり、文字の外側と右枠を含む7,200画素は一致した。両方式の入力欄、警告、選択確定とAboutのアクセシビリティ上の値・位置は一致した。証拠は `candidate-style-{direct,legacy}/edit/` と `pixels/*.json`。

48 kHzの実機Core Audioで固定Seedの試聴を行った。採取時点までの非ゼロフレームはReskiaが83,411、JUCEが79,827で、ピークは両方式で約0.01971。Stop Previewの後は無音で、期限超過・外部コールバック欠落は各0件だった。Cancelで閉じ、プレビューケースとメニューケースの両方でProjectと素材の全ハッシュを保持した。証拠は `candidate-style-{direct,legacy}/preview/`、`native-case.zsh`、`style-menus.zsh` と `style-menu-actions.zsh`。[StylePlayerの先行受入](macos-reskia-alert-text-2026-11-29.md#styleplayerの専用入力欄)

## StylePlayerの生成・保存・別起動

別の作業コピーで名前を `ReskiaStyleProof`、Seedを12345、長さを4としてComposeを実行した。対応する装飾Patternがないため通常Patternを使う通知が出た。両方式の通知の文言・配置は一致し、OKで閉じてProjectを保存した。生成したSegmentを別プロセスでTreeから開き、Primaryに表示されたことを確認した。RIFFの独立読取で規則版1、Seed 12345、4小節を照合した。別々に生成されたSegmentと所有BandのGUIDに32バイトの差があり、この2つを揃えるとSGPの全バイトが一致した。

再起動後のExport AudioからmacOSの保存パネルを開き、0〜12,288 tickを48 kHzで書き出した。両方式のWAVはステレオ16 bit・768,000フレームで、信号を含み全バイト一致した。SHA-256は `1bf91b3ae60ac6262d460e9dd7e34273da306d5cef85ea976d46cd0013000352`。保存済みProjectと素材は、書き出し前後でハッシュを維持した。証拠は `compose-style-{direct,legacy}/{edit,export}/`、`style-compose-actions.zsh` と `verified-styleplayer-compose.json`。

## プラグイン割当と編集窓

`Rack comparison.pro` の入力SHA-256は `c6de15db4e74cf32b538a527f05668ac2fabd2250db925c15553a1209632dbfb`。先行試験で合成した2種の署名済みVST3を使い、一時配置した後に回収した。再試験では `plug-ins/` で `zsh ./installed.zsh parameter zsh ./probe-final.zsh parameter` を実行し、専用編集窓では2か所の `parameter` を `dedicated` に変える。[素材の来歴とビルド](macos-reskia-plugin-editors-2026-11-29.md#更新したarm64配布候補)

Add-InsのPlug-in InstrumentsでScanを押し、候補から各VST3を選択してPChannel 1に割り当てた。割当の行・ラベル・一覧と候補ポップアップはReskiaからAppKitに表示された。各行でOpen Editorを押し、ホストの汎用編集窓とプラグイン提供の専用窓を個別に開いた。汎用の横スライダーはAppKitバッキングへのReskia描画をログで確認し、操作したスライダーの13,440画素が両方式で一致した。専用窓はプラグイン自身が描画し、両方式で入力欄・位置と寸法を保持した。専用窓の比較領域193,200画素のうち、ウィンドウ端の372画素に最大4階調の差があった。各窓を閉じると割当窓のOpen Editorボタンへフォーカスが戻った。

Probe Levelを0.20から0.65へ変更し、Projectを保存した。別プロセスで0.65を復元した。保存した割当のプラグイン状態をRIFFから独立に読み取り、両方式と両プラグインで一致した。48 kHzの実機Core Audioは全4実行で発音し、停止後のピークと期限超過・外部コールバック欠落は0だった。

別起動したオフライン書き出しで0〜3072 tickのWAV全4本が全バイト一致した。SHA-256は `20b572d6bfea2017ff74e6bb6880e902c5688f76c3a2b7583fbb3429967cc561`。PChannel 1の確認音の変化と、2つの対象外区間が先行の基準出力と一致することを独立に検査した。保存内容・復元値・実機コールバック・WAVは `plug-ins/classic-{parameter,dedicated}-{direct,legacy}/`、独立検査は `plug-ins/verify-plugin.py` と `plug-ins/verified-results.txt`。試験用VST3は `plug-ins/removed-plugin-install/` に回収した。

## 日英のHelp

`Count Study.pro` の別コピーを日英1280 pt・2倍で開いた。入力ProjectのSHA-256は `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440`。F1でセグメントの記事を開き、Containerへのリンク、戻る、索引の選択とキャレット、Pattern Track Properties、文字拡大、検索の空結果、検索から記事を開く操作、戻る／進むと目次への移動を比較した。検索から日本語の「切り替え、境界、発音の継続」と英語のMessage Windowを開いた。両言語で、文脈から開いた記事、索引、検索結果、開いた記事、印刷取消し後と文書復帰後のAX出力は、描画方式間で一致した。

Command＋Pで開くPrintはmacOSが描画する。4実行で同じ矩形を確認し、Escで印刷を取り消した。Command＋Wで元の `Six Eight` に戻り、Projectと素材の全ハッシュを維持した。通常ログでHelpの背景、ナビゲーション、目次と索引・検索、空結果、本文・表・リンクのReskiaからAppKitへの出力を確認した。再試験の入口は `help/launch.zsh` と `help/help.zsh`。証拠は `help/{ja,en}-{reskia,juce}/edit/`。[文字入力の先行試験](macos-reskia-tree-help-input-icons-2026-11-29.md#helpの日本語入力) · [倍率とスクロールの先行試験](macos-reskia-help-scroll-2026-11-29.md)

## Containerの名前と参照Alias

`Container ToolGraph Proof.pro` を英語1280 pt・2倍で開いた。入力ProjectのSHA-256は `6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`。TreeからShowcaseを開き、名前の選択・取消しと `Layout Container` への確定、Undo／Redo、保存を比較した。Reference Runtime行のPropertiesで `Start` の仮編集を取り消し、`CueLayout` への変更を確定した。UndoとRedoのたびに保存した。別起動で `Layout Container` と `CueLayout` を確認した。

名前とAlias変更の6段階のCOPが両方式で全バイト一致し、最終のSHA-256は `e3c2a544f028484f895e9b6452e4834eba8d70c09e5e80ca61a32f4ffb52c906`。独立RIFF読取で、Projectの変更が対象子文書の名前・サイズ・更新時刻に収まることを照合した。別起動のPlay Aliasでは48 kHzの実機Core Audioで両方式ともSecondaryを再生し、期限超過・外部コールバック欠落は0件だった。名前、一覧とAliasのReskiaからAppKitへの通常出力を確認した。証拠は `graph-next/candidate-container-{direct,legacy}/{edit,reopened}/`、手順は `graph-next/run.zsh`、Projectの検査は `graph-next/verify-project.py`。[名前・Content Identifierと範囲WAVの先行受入](macos-reskia-container-input-2026-11-29.md)

## 候補別の通常描画

先行の17実行に今回の14実行を加えた。31実行で描画名110種類を確認し、測定した範囲の通常時の暗黙のJUCE描画・合成は0件だった。Timelineの位置線用の背景読み取りはReskiaの一時画像で行われ、その後のAppKitバッキングへの出力を確認した。プラグイン提供画面とmacOSのPrint・保存パネルは所有元に応じた開閉と復帰を確認した。集計は `covered-routes.json` と `coverage.py`。アプリのソースに変更は加えていない。

今回のオンラインの物理画面はEV2785の1台だった。倍率の異なる物理画面間の移動は未確認。最終候補の全対象面の統合受入と合わせて既定切替の判定に引き継ぐ。
