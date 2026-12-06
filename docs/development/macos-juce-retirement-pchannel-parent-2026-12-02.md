# PChannel一覧の親フォーム

## 描画と候補

ToolGraph・Band・Muteが共用する `PChannelListDialog` の親フォームを移行した。背景、見出し、グループ枠、候補名、スピン、Add／Remove・OK／Cancelは `PChannelFormPaint` からReskiaの専用AppKitビューへ提示する。候補の入力はAppKitの `ClassicTextInput` が担当し、10桁制限と数字以外の除去を使う。上下キーの増減を既存の候補更新処理へ渡し、Returnは候補を追加する。既存の一覧とスクロールバーの専用面、行選択、モーダル結果・リビジョンの確認、履歴と保存は共用する。標準ReleaseではAppKitがタイトルバーとウィンドウを持ち、旧フォーム描画と数値TextEditorは比較構成に残る。フォーム描画のコンパイル依存と未定義シンボルにJUCE参照は0件だった。[フォームと入力](../../apps/desktop/src/editors/PChannelListDialog.h) · [描画](../../apps/desktop/src/appearance/PChannelFormPaint.cpp) · [コンパイル依存](../../local/juce-retirement-dec01/pchannel-parent-final-candidate/paint-deps.log) · [未定義シンボル](../../local/juce-retirement-dec01/pchannel-parent-paint-undefined.txt)

先行候補の実行ファイルは `8acf27db96d83474fccf284000892a270298d2901cb2ce40f696070d485afaac`。標準Releaseのad hoc署名済みarm64 ZIPは `58ce62054ed5789aaca34f267976d245cb38d04b463b3e28d7c7372662f8701c`、新規展開した実行ファイルは `244394a0d3bfb95f17d6eed8cca28d452cf6d2ecb68989165402fe23ba553b8c`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を検証した。CTestは標準160件と比較構成159件が通過した。[候補とハッシュ](../../local/juce-retirement-dec01/pchannel-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/pchannel-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/pchannel-parent-final-compat-ctest.log)

## 編集と保存

`Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）の作業コピーから `Velocity Order.tgp`（`ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`）を開いた。Insert PChannel Groupで初期候補2と空一覧を表示した。増減ボタン、上下キー、11桁の入力が10桁に収まること、数字を含む入力から余分な文字が除かれることを確認した。既存グループの1と上限超過の値ではAddを無効にした。TabとShift＋Tabで入力とAddを往復し、Returnで単独追加してRemoveで取り消した。Esc後に入力ファイル一式を保持した。[ToolGraphの先行画面](../../local/juce-retirement-dec01/pchannel-parent-toolgraph-reference/) · [標準候補の操作](../../local/juce-retirement-dec01/pchannel-parent-toolgraph-final/)

Add Next 16で2〜17を確定し、Undo／Redo、保存、別起動でのグループ再表示を確認した。保存TGPは先行と全バイト一致し、SHA-256は `93810017a58f3523da4c0b35f81cbea8392a358d844d6302bdd54126ac318f7f`。[保存・別起動](../../local/juce-retirement-dec01/pchannel-parent-toolgraph-final/)

日本語のBandは `BandProject.pro`（`b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6`）の `Standalone Band.bnp`（`63025f5029e862f2d5c5553a01cdc8c5f7b8061e31d4f58e9f0130a72522bc42`）で、英語のMuteは `Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）の `Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）のMute行から開いた。両方で17を追加し、Escと再表示、確定・Undo／Redo・保存と別起動を確認した。保存BNPとSGPは各先行と全バイト一致し、SHA-256はそれぞれ `baf2e7059ad5cf30e126acd4d480eb46d45bd3db25fc9860ae860bd6f13afe50` と `6b7517db265bba1caab8f3df3d7cf3ccb10fc22f3b4dfe1ecae2b53220a6ed10` だった。[Bandの操作と保存](../../local/juce-retirement-dec01/pchannel-parent-band-final/) · [Muteの操作と保存](../../local/juce-retirement-dec01/pchannel-parent-mute-final/)

## 表示と復旧

英語・日本語の1×／2×で初期状態と編集途中を比較した。タイトルバーを含む窓はToolGraphとMuteが448×227 pt、Bandが340×194 ptで、各比較の位置と寸法が一致した。英語2×のToolGraphの初期画像では406,784画素のうち9,938画素が変わった。グループ見出しの文字幅は先行124 px・標準125 px、PChannelの見出しは86 px・86 px、OKは25 px・25 pxだった。文字の位置、選択色、入力とボタンの操作範囲をGUIで照合した。[表示の比較](../../local/juce-retirement-dec01/pchannel-parent-layout.txt) · [文字幅](../../local/juce-retirement-dec01/pchannel-parent-text-ink.txt)

編集途中の診断PNGは896×398 px、SHA-256は `6f149c5391bb43f8a86fe8bc4b9db150f59e1b715df59e573f7976cdb67eedd3`。通常表示からタイトルバー相当を除いた比較で356,608画素のうち5,575画素が変わった。入力値、選択色、各ボタンを視認した。初回サーフェス失敗ではAppKitの状態表示を確認し、復旧後に入力した。2×→1×→2×の失敗注入では直前のReskiaフレームを保持し、復旧後の入力候補18とAXの全出力が元の状態と一致した。内容画像の画素差は919、1階調を超えた差は896、最大差は7だった。共用する入力の回帰としてScript ContentのChange Content Identifierを診断し、先行の700×308 pxと全画素一致した。[診断PNGと通常表示](../../local/juce-retirement-dec01/pchannel-parent-diagnostic/) · [初回復旧](../../local/juce-retirement-dec01/pchannel-parent-initial/) · [倍率変更と復旧](../../local/juce-retirement-dec01/pchannel-parent-resize/) · [内容画像の比較](../../local/juce-retirement-dec01/pchannel-parent-resize-content.txt) · [共用入力の再試験](../../local/juce-retirement-dec01/pchannel-parent-content-identifier-regression/)

## 音声の照合

3入口の入力・編集後それぞれを固定範囲で書き出した。先行と標準の組ごとに範囲WAVが全バイト一致し、各素材では入力と編集後の同じ範囲も一致した。48 kHzの出力はToolGraphが3,072 tick・96,000フレーム、Muteが11,520 tick・360,000フレーム、Bandが6,144 tick・192,000フレームだった。先行・標準の編集後をMacBook Proのスピーカー出力で再生し、6実行のCore Audio callbackで信号と再演奏、両Stopの出力ピーク0を確認した。物理ディスプレイ間の移動と、スピーカーからの音響録音・聴取は全体受入へ引き継ぐ。[WAV、保存値とCore Audioの照合結果](../../local/juce-retirement-dec01/pchannel-parent-audio/summary.json)

後続候補 `c92c15f9…` で共用する横SequenceのPChannel欄を再試験した。`EditPosition.sgp` で一覧からの取消し、手入力23の確定、無効値0の拒否と35のEscを確認した。PChannel 23へノートを入力して保存し、別プロセスで同じノートのPartを復元した。[横Sequenceの操作と別起動](../../local/juce-retirement-dec01/pchannel-parent-shared-sequence-input/)
