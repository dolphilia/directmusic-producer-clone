# Container FilesのSort By

段階2の1bで、Add/Remove Container FilesのSort Byを `ClassicComboPaint` と `ClassicChoicePopup` に接続した。閉じた欄は親窓の専用AppKit面に提示し、英語2×では候補をAppKitのパネルに提示した。Name・Type・SizeのIDを既存の並べ替えに渡す。診断PNGは既存の `--snapshot-alert-choices` から、表示中の候補と同じサーフェスを読む。Sort Byの見出し、親窓、所属一覧の行は台帳の後続項目で扱う。[実装](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [比較素材の来歴](ui-fidelity-uif-07-408-2026-11-19.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `b078b2cff3ae6c65309d55286dd7830a85edc4f7cb0b750f8d2a010c216d2b0d` |
| 比較用ZIP | `8b790aa596226899a9b795c97240ba27af05ab06e71af7b566c6ca50f735a2ab` |
| 作業候補のarm64実行ファイル | `249b5558d1828856f1cda9dbe9a7ede9e9650dde6f7f6fe2be8c8f5fdeb602e7` |
| 作業候補のZIP | `51af7afa6e5813ede1b3cd86c2dc10d6b2e871785a53e8355efc6bfb9f93cacc` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `FarmGameProject.pro` | `e36e111133304bc1a1a86d81bc7d63a33312412e8c41a188efa135fcb029698a` |
| `Container2.cop` | `92e8642511325f8937c5719f562c5267b36bb6afe573953e85d3af77afd39f5e` |
| `FarmMusic.spp` | `d2ed2e84c202203d6b8b8ff75ef2b769c79868f848748fb2ef7df84a930b3577` |

署名済みZIPを空の場所に展開し、arm64とアドホック署名を確認した。標準Releaseの全160 CTestとReskia無効の比較構成の全159 CTestが成功した。章内の画面試験は音声ハードウェアを開かない試験用ライブラリを用いた。候補ごとに24ファイルを別の作業コピーへ複製し、`--open`、`--ui-settings`、`--monitor-probe`、`PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1` で起動した。[署名・CTest・展開候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/container-sort-native-initial/>) · [Reskia無効の比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-container-sort-native-initial-ctest.log>)

## 英語1280 pt・2×の通常入口

Treeで `Container2.cop` を選び、ReturnでDesignerを開いた。Add/Remove FilesからSort Byを開き、Name→Type→Sizeを選択した。最後にEscでSizeを保持し、Cancelの後に開き直すと初期値のNameに戻った。所属に手を加えずOKで閉じると、24ファイルのSHA-256が試験前と一致した。

閉じた欄は旧・新とも `1128,554,106,26` pt。候補行は幅106 pt、高さ24 ptで、開くと現在値の行が欄と重なった。3回の一覧のクリック領域と重ね順が一致した。Name選択中の比較領域31,376画素では883画素に最大RGB差166があり、チェックと文字の輪郭の範囲に集中した。新候補の診断PNGと通常画面の共通領域では同じ31,376画素中55画素に最大RGB差1があった。[比較用候補の画面・候補行・入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-sort-old-en2-entry/>) · [新候補の通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-sort-new-en2-entry/>)

## 日英1×／2×の並べ替え

英語1280 ptと日本語900 ptの1×／2×でAvailable Filesを上下にスクロールし、22候補すべての順序をファイル名、拡張子、バイト数から独立に求めた期待値と照合した。4条件ともName・Type・Sizeと同順位のName順、3候補の矩形、Esc、Cancel、再度開いたときの初期値が一致し、24ファイルのハッシュを保持した。Name選択中の一覧全体の画素差は1×で8,056画素中399画素、2×で32,224画素中883画素だった。[全4条件の並び、配置、画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-sort-order-matrix.json>)

## 所属編集とサーフェス故障

英語1280 pt・2×で、Typeを選んでBGNightをEmbed Runtime、BGDawnをReference Runtimeへ入れた。Sizeへ切り替えたときも両所属が表示された。Resetで両方を空にし、Typeで同じ所属を設定してOK、保存、Undo、Redo、別プロセスから再表示した。比較候補と作業候補の保存一式が全バイト一致した。独立RIFF読み取りで相対パスと元SGPのGUID、BGNightの `cobu=0` とBGDawnのReferenceを照合した。`Container2.cop` の保存SHA-256は `bc51b9a0899c4a784b8ca198c64fccf71f8a8a9f07e2b9135ce4150f0b58c095`。別起動後は両所属を復元し、Sort ByはNameで開いた。

同じ候補で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial`、別の試行では `resize` に設定した。初回はAppKitの状態表示を採取し、再描画後にTypeを選んだ。リサイズでは同一画面を2×→1×→2×に変更し、Reskiaの前フレーム保持をログで確認した。倍率を戻した一覧は往復前と32,224画素が一致した。両試行で同じ所属編集・履歴・保存・別起動を行い、通常試行と保存値が一致した。[所属、独立RIFF、失敗復旧の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-sort-membership-comparison.json>)

## Script ContentとSegment内Container

`FarmMusic.spp` のScript DesignerからContainerを開き、Add/Remove Filesを操作した。Segment側は同じ素材から `BGDawn.sgp` に空のSegment Linksを追加し、TreeのSegment LinksからF11でContainer Propertiesを開いた。この素材の `BGDawn.sgp` は `333e93dbf86858ecb832d67278c54761af7d6bb1ee23d65f008da50452270d7d`、Projectは `e0e22e0f73626df0812854a47d5f5f5fc11974477281906308ab3d6a2e6b43f4`。

両入口の英語1280 pt・2×でName→Type→Size、Escで現在値保持、Cancelを照合した。3候補の幅・位置とクリック領域が旧・新候補で一致し、Segment内ContainerのReference側は無効だった。両入口で全ファイルのハッシュを保持した。標準ReleaseではSort By専用のJUCE ComboBox／PopupMenuへの入口を外した。親フォームと3一覧の描画、および物理画面間の移動は後続の台帳行で扱う。[共用入口の矩形とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-sort-shared-comparison.json>) · [Segment内Containerの素材と生成手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-segment-fixture.8sHs1V6I/>)
