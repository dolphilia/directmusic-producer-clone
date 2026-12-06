# ChordmapとStyleの参照欄

2026-11-30（日本時間）。段階2・1b。浮動Propertiesの参照欄を `ClassicComboPaint`、候補一覧を `ClassicChoicePopup` で描くようにした。欄は親のAppKitビューに載せ、一覧は独立したNSPanelの専用NSViewに載せる。候補0件でも空の一覧を表示する。Chordmapは候補をキーボードで移動した後にEscで閉じると選択を反映し、StyleはEscで取り消す。参照の変更は既存のTimelineの編集コマンドに渡す。[参照欄の設定](../../apps/desktop/src/editors/ProducerProperties.cpp#L5860) · [一覧の描画と入力](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済みarm64実行ファイル | `9692509a110fcd8bcce46f0425d4d90b47dc69311b4ea8b6adf4c184d5f5927a` |
| 新候補の展開済みarm64実行ファイル | `c05308b12cecde4953241da9dec3861e373a3f17fc09af3aed7112d240d6e28b` |
| 新候補のアドホック署名済みZIP | `1b32eb9933d09eca88c5c2759c27aec953c1849320f8305be33d3e4235b7ab12` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| Chordmap候補0件の `Project2.pro` | `3fcfdd9226ce236f195123494bfbdf347bd22043f04b85f4abac6a671bc1765d` |
| Chordmap候補1件の `Project2.pro` | `72bf13eef9bd14b5d9812a6d6fb00f46567843a7d75c129753838c0b16ba6d5d` |
| Chordmap未割当の `Segment1.sgp` | `f465437cf706b216aed8eb227be6831bef694bc3906b6d69e3c326f76c07b896` |
| Styleの作業用 `External Style Study.pro` | `c3e5bdddc7777a78aeba6bf16f1a260d7ea15117ed7fbacb9146a21e281066f5` |
| Styleの作業用 `External Style Segment.sgp` | `934901eb9bff7154e7decdb8bf6bde017e87c36877f0db5876da54632f71c34d` |

署名済みZIPを空の場所に展開し、`lipo` でarm64、`codesign --verify --deep --strict` で署名を確認した。標準Releaseの全160 CTestとReskiaなしの比較用Releaseの全159 CTestが成功した。`ClassicChoicePopup_mac.mm` を含む描画ターゲットのコンパイル依存にJUCEヘッダーは出ていない。実機は候補ごとに `--open`、`--ui-settings`、`--monitor-probe` で別の作業コピーを開き、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面試験では診断用のライブラリでCore Audioの機器列挙を省いた。[候補の署名とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/property-reference-native/sha256.txt>) · [標準ReleaseのCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/property-reference-native/ctest.log>) · [比較用ReleaseのCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-property-reference-native-ctest.log>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/property-reference-native/reference-popup-deps.txt>)

Chordmapの候補なしにはUIF-06-77、候補ありにはUIF-06-79の保存済みProjectを使った。StyleはGUI-05Eの生成元を現行の `producer_project`、`producer_formats`、`producer_music` でビルドし、参照を追加する前のProjectを作った。候補ごとの入力・設定・保存値は試行ディレクトリのSHA-256にある。[Chordmapの比較素材](ui-fidelity-uif-06-77-2026-11-16.md) · [候補ありの素材](ui-fidelity-uif-06-79-2026-11-16.md) · [Styleの生成元](../../local/evidence/gui05e-style/fixture.cpp)

## Chordmapの表示と編集

`Project2.pro` のTreeから `Segment1.sgp` を開き、第1小節のEmptyを選択してF11、参照欄の矢印をクリックした。英語1280 pt・2×では候補0件の一覧が旧・新とも `776,536,222,79` pt。70,152画素は全画素一致した。空の一覧で方向キー・Home・End・Page Up／Down・Returnを送り、Escで閉じた。参照欄のフォーカスが復帰し、Projectのハッシュを保持した。[候補0件の画像・操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-new-empty-en2-check/>)

候補ありの素材では、未割当の欄と1行の一覧を開いた。一覧から直ちにEscを押すと空欄を保持した。下キーを押すと点線がある青い候補が出て、Escで `Project2: Chordmap1 Major` を確定した。Undoで空欄、Redoで候補名に戻り、保存後の別起動で参照を復元した。独立RIFF読取で第1小節の `pfrf/stmp=0`、`DMRF/name=Chordmap1`、`DMRF/file=Chordmap1.cdp` を確認した。保存した `Segment1.sgp` は旧・新とも `d9a38145eb59b6baa8dc57ae4fcc7ff5ebd025b1970a8ee73b7dd3550b1db905`。英語2×で閉じた空欄は15,984画素で一致し、選択行の差は11,544画素のうち1,375画素で文字の輪郭内に収まった。[旧候補の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-old-assigned-en2-check/>) · [新候補の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-new-assigned-en2-check/>)

## Styleの表示と編集

`External Style Study.pro` のTreeから `External Style Segment.sgp` を開いた。Styleレーンの第1小節でOption＋Returnを押して空の参照を挿入し、Style Propertiesを表示した。両候補で浮動窓を同じ位置へ移動してから、参照欄を開いた。下キー後にEscを押すと空欄を保持し、再び下キーとReturnを押すと `External Style Study: Heartland Study 4/4` を確定した。Undo／Redo、保存、別起動で空欄と選択値の復元を確認した。保存物の `strf/stmp=0`、`DMRF/name=Heartland Study`、`DMRF/file=Sources/Heartland Study.stp` が一致した。Segmentに取り込んだBandのGUIDは試行ごとに生成され、各試行の `sban` は対応する新しいGUIDを参照していた。そのGUIDの2箇所を正規化するとSegment全体が同じになった。[旧候補の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-style-old-en2-left/>) · [新候補の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-style-new-en2-left/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-riff.py>)

英語2×の候補ありは両欄とも一覧が222×13 pt、行が11 ptだった。文字の黒画素の幅はChordmapが123.5 pt、Styleが185.5 ptでそれぞれ旧・新が一致した。選択中のStyle一覧は11,544画素中2,021画素に差が出た。候補名の輪郭内の差で、欄と一覧のアンカー、白地、選択色は一致した。日本語900 pt・1×でもStyleの候補の取消し、確定、Undo／Redo、保存と別起動を確認した。[候補の文字幅と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-pixels.txt>) · [日本語1×の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-style-ja1-new-matrix/>)

生成時のProjectにStyleを登録しない素材でも同じ入口から一覧を開いた。英語1280 pt・2×で旧・新の一覧が `359,460,222,79` pt、Esc後のフォーカスはStyle欄。素材のファイルハッシュを保持した。[候補0件のStyle](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-style-empty-en2-new-matrix/>)

Style割当後に別々の作業コピーのSegmentを開き、0〜12,288 tickを48 kHz・16-bitステレオWAVへ書き出した。旧・新とも411,429 frames、ピーク1,343で、WAVのSHA-256は `36535589021e197af81bb223535e615a6bb2188fb42f1bbb7a196f1b6d311a58`。参照変更を含むCore Audio実機再生は統合試験に引き継ぐ。[範囲WAVと結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-style-range-wav/>)

## 診断とサーフェスの復旧

日本語900 pt・1×で `--snapshot-properties` から浮動Propertiesの閉じた欄を391×172 pxのPNGへ採取した。通常表示の独立パネルは画面キャプチャとAX、AppKitウィンドウの座標で照合した。独立パネルを含むアプリ内診断と、倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[アプリ内診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-empty-ja1-new-verified/diagnostic.png>)

英語1280 ptで `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` をそれぞれ `initial` と `resize` に設定し、Chordmapの空一覧を開いた。初回は `Choices unavailable` を表示し、同じパネルを白い一覧へ再描画した。倍率変更は同じ画面で一覧を出したまま2×→1×→2×。前フレームを保持したログを確認し、2×復帰時の70,152画素は変更前と全画素一致した。復旧後にEscで欄へフォーカスが戻り、入力ファイルのSHA-256を保持した。[初回の状態](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-empty-en2-initial/first-surface-06.png>) · [初回の復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-empty-en2-initial/first-surface-09.png>) · [倍率往復のログと画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-empty-en2-resize/>)

共有する選択一覧は `EditPosition.sgp` のSequence Track Groupで再試験した。下キーで即時確定し、Esc、Undo／Redo、保存、別起動を照合した。[Track Groupの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-regression-track-group/>)

## 次のAdd Parameter

同じ候補の英語1280 pt・2×で `Param Proof.pro` の `Velocity Arrangement.sgp` を開いた。Velocity曲線の右クリックメニューから `Add New Parameter...` を押して、DMOsが選択されたAdd Parameterを表示した。Stageの初期値は `from the Segment's audiopath`、Objectは `Waves Reverb / Buffer 2`。ParameterとOKは無効だった。Stageを開くと親窓内に13 ptの2行が出た。Escで閉じ、親のCancel後に作業コピーのハッシュが入力と一致したことを確認した。[Stageの候補と操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/property-reference-next-add-parameter-embedded/>)
