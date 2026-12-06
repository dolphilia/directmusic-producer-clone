# Choose DLS InstrumentのInstruments一覧

## 先行候補の比較基準

候補 `e019686dc04668d8a57dd188aa02aba27b2bf46edb93b6819e3e81b54aebd5ac` の英語1280 pt・2×で、`BandProject.pro` のTreeから `Standalone Band.bnp` を開いた。PChannel 1を選び、BandのAssign DLSからChoose DLS Instrumentを表示した。ProjectのSHA-256は `b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6`、Bandは `63025f5029e862f2d5c5553a01cdc8c5f7b8061e31d4f58e9f0130a72522bc42`、`Mac Tone.dlp` は `988c7a59af8f97f9bb17b62eca93d54e75121affd159d59c576ad6b3fadf6001`。作業コピーを `--ui-settings`、`--open`、`--monitor-probe` で開き、Reskia部品とAppKitの窓を有効にした。機器照会を省く試験用ライブラリを使った。[通常入口・画像・AX・ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-settings-aligned-next-baseline/>)

単一のInstrument 1を選んだ状態ではAX行が313×16 pt、Bank Hi 0、Bank Lo 0、Patch 41だった。スクロールを比較するため、既存の波形poolと先頭のInstrumentを保持し、異なるBank／Patchと識別子を持つ11行を追加した作業用DLPを生成した。SHA-256は `a38f1f45bcc7eb365d129ed25303773bab7f844c1fe7a83fa99fcdb542cf61d3`。長い一覧の行は305×16 ptで、Endから最終行Chooser Tone 12を選ぶとBank Hi 2、Bank Lo 3、Patch 52を表示した。Homeで41に戻り、EscでBandに復帰し、Project一式のハッシュを保持した。長い一覧の初期PNGは `deb82bc3aaa1f7dfef0ae07c1e7d4360f1446acbf34f385dc49e2b4287aced43`、末尾は `ed7a1e26f6d1b0ebf484e9f9f64432b09fd453ce18d7adaa4ffdd66c866ffab6`。[長い一覧の比較基準](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-settings-aligned-dls-long-baseline/>) · [作業用DLPの生成手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-chooser-materials/>)

空一覧は、既存のBandが参照するMac Toneを保持したまま `Empty Tone.dlp` を追加した作業用Projectで採取した。ProjectのSHA-256は `d881c76ab4d3d9179b90597a573d8a5473884182064de059d79f8928a858108d`、追加DLPは `cbd6137a2b1f9cb60d20e4d4143bc76bf649a882a2198ab5472239fe3a2a2a71`。DLS CollectionsをキーでEmpty Toneに替えると、白地のInstrumentsに行が表示されず、OKが無効になった。Bank Hi／Loは0／0、Patchは呼び出し元の54に戻った。EscでBandに戻り、Projectのハッシュが一致した。空一覧のPNGは `42354deab22933445f5111eebe5e55560bc80bfedd94cefaa5f964e8f129d1ad`。[空一覧と取消しの比較基準](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-settings-aligned-dls-empty-selection-baseline/>)

先行候補では `DlsInstrumentDialog::paintListBoxItem` が文字と選択を描き、`ProducerChoiceList` が枠と点線を描いた。`DLS instrument choice rows` と `Choice list frames and focus` がReskia変換を介してAppKitバッキングへ提示された。長い一覧には既存Viewportのスクロールバーが出た。[先行の空一覧と別入口](ui-fidelity-uif-05-10-2026-11-14.md)

## 実装と候補

標準ReleaseのInstruments一覧は `NativeFramedChoiceList` が行、白地、ベベルと点線を描き、`NativeScrollbar` が長い一覧のバーを描く。それぞれ専用AppKitビューへ提示し、行の位置と選択、入力、AXは既存のViewportと一覧モデルから受け取る。固定ReskiaのSkParagraphで、長い名前を横70％まで収め、それでも収まらないときは省略する。初回候補 `eb2de51d…` では日本語名が2×で261 pxから221 pxに縮んだため、日本語を含む音色名の組版を13 ptに調整した。DLS CollectionsとBank／Patch欄の描画は個別の台帳行に引き継ぐ。[一覧の入力と専用ビュー](../../apps/desktop/src/Main.cpp#L1380) · [行の組版](../../apps/desktop/src/appearance/ChoiceListPaint.cpp)

受入候補のad hoc署名arm64 ZIPは `afcaf4983d70dc644ecf638012cbb20b25b4f50943e402fb26626433997babc2`。新規ディレクトリへ展開した実行ファイルは `87e6e710bdd16e139ec622e2793e16d02824feb25872542bf6f4f239227978bd`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。標準Releaseの160件と比較構成の159件のCTestが通過した。旧描画名 `DLS instrument choice rows` は標準実行ファイルから消え、独立ラスタのコンパイル依存にJUCEは0件だった。[候補、署名、ビルド・依存の証拠](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-list-aligned/>) · [比較用CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-list-aligned-compat-ctest.log>)

## 通常操作と保存

両候補の作業コピーを使い、BandのAssign DLSからEndでChooser Tone 12を選び、Bank Hi 2、Bank Lo 3、Patch 52を表示して確定した。移行候補ではPChannel Propertiesの音色メニューからOther DLSを開き、同じ選択を確定した。保存BNP、Undo／Redoのマニフェストは3経路で一致した。移行候補の別プロセスでBandを開くと、PChannel 1に `Chooser Tone 12 (DLS)` が表示された。保存BNPのSHA-256は `f156fca1106d7ebfb0f620799d74f9253b4fd2c84e88d60a5525bf3391e20dff`。[旧候補の保存と履歴](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-old-en2-final-save/>) · [移行候補の保存と別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-aligned-en2-reopened/>) · [PChannel Propertiesの入口](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-aligned-properties-en2-save/>)

日本語2×の追加素材 `63d749d4ffc635abc5d8700aa8962943ba8042c375948e68122e43facb299026` で、日本語名のインク幅が旧候補261 px、調整済み候補262 pxになった。長い英字名は全体を表示し、さらに長い英字名は右端で省略した。英語2×の通常名は初期選択113 pxと末尾選択152 pxで、先行候補と一致した。[日本語名と長い名前の画像・AX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-aligned-label-ja2-visual/>) · [素材の生成](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-chooser-materials/label-materials.py>)

英語1280 ptと日本語900 ptの各1×／2×で、12件の一覧の行位置、クリック領域、フォーカス、Home／Endと読取り値が一致した。2×の一覧142,380画素のうち初期選択で差が出たのは5,242画素、End後は5,398画素だった。1×では初期選択で35,595画素中2,506画素に差が出た。スクロールバーは各倍率で全画素が一致し、Empty Tone選択後の空一覧は142,380画素が一致した。単一一覧の2×では文字の輪郭に558画素の差があった。[全条件の画素・AX比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-chooser-acceptance/final-screen-comparison.json>) · [通常操作と起動設定](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-chooser-acceptance/chooser.zsh>)

## 診断と復旧

`--snapshot-alert-choices` はChoose DLS InstrumentのAppKitコンテンツを採取する。End後に採取した726×506 pxのPNGのSHA-256は `7371c218a0af25d9dd4c6ed8fa9b759803ab80040e42455bf9cf6d04be3b15e6`。通常の画面撮影とは行とつまみの位置が一致し、一覧全体のRGB差は最大21だった。`PRODUCER_DLS_CHOOSER_SURFACE_FAILURE=initial` でAppKitの状態表示 `51a7c3e7ef25047b47062807264fcf22f1d967cd7cfec44126b77a5bfe382a04` を撮影した。復旧後の診断PNGと保存BNPは通常時と全バイト一致した。`resize` の2×→1×→2×では前フレーム保持をログに記録し、2×復帰後の一覧142,380画素、AX、保存BNPが通常時と一致した。倍率の異なる物理画面間の移動は統合試験へ引き継ぐ。[通常の診断と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-aligned-en2-save/>) · [初回の失敗と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-dls-final-initial-en2-save/>) · [倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-dls-final-resize-en2-save/>)

## 独立した保存値と音声の照合

独立RIFF読み取りで、PChannel 1の元のPatch 54がBank Hi 2・Bank Lo 3・Patch 52のパック値131,892とMac ToneのGUIDに変わり、他のBandチャンクが維持されたことを確認した。保存された音色割当を、同じ `Band Host.sgp` の発音位置192 tickにあるPChannel 33へ適用した音声照合用の作業コピーを用意した。0〜6,144 tickの48 kHzステレオWAVは両候補とも192,000フレーム。割当前は `5c4cdbf5b6780b632655117fd00b992ffbe5c948d7f682098d5099151370a399`、割当後は `ad8a8287d2b30dba8ca2f7c3a2fde42f3276226fb8582da9d7100f886ac12cea` で、各状態のPCMは候補間で全バイト一致した。[独立照合の手順と結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-chooser-acceptance/save-and-audio.json>)

診断用ライブラリを外し、保存した割当を実機のCore Audioで再生・停止・再演奏した。両候補とも「MacBook Proのスピーカー」の48 kHzで256回のコールバック、41,760フレームのDLS発音、停止後のピーク0を記録した。音響録音・聴取は統合試験へ引き継ぐ。[Core Audioのログと試験用ファイル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-chooser-acceptance/audio/>)

## 共用部品の回帰

Create New File(s)の種類一覧を通常のキーボード入口で開き、選択・複数選択とEsc後の保存値を再試験した。Pattern Part Displayでは19件の長いラベルを開き、スクロールバーとホイール、Home／Endを再試験した。[Create New File(s)の回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/new-file-list-tests/dls-native-list-regression/>) · [Pattern Part Displayの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/dls-native-pattern-list-regression/>)

## 次のDLS Collectionsの比較基準

候補 `87e6e710…` の英語1280 pt・2×で、Mac ToneとEmpty Toneを登録した `BandProject.pro` を開き、Treeの `Standalone Band.bnp` → PChannel 1 → Assign DLSからDLS Collectionsを開いた。欄は236×19 pt、2候補は各236×11 pt、外周を含む採取範囲は238×24 pt。候補一覧のPNGのSHA-256は `ca381e5f02d841da24f8ee3ce45de2d161acc8ecb14402b32e213c728b52d17b`。キーでEmpty Toneに替えるとInstrumentsが空になり、OKが無効になった。EscでBandに復帰し、Project一式のハッシュを照合した。次は閉じた欄と展開した候補をReskiaとAppKitへ移し、Instrumentsの更新、確定・取消し、フォーカス復帰を再試験する。[DLS Collectionsの画像とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-next-collection-en2/>)
