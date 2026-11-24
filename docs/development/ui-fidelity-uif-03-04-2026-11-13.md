# UIF-03-04 ノートの矩形選択と混在表示

## 原版の根拠と受入条件

- O。4/4、1拍4グリッド、約96 px／小節。短いC5は開始192・長さ191、長いD5は開始3648・長さ959。ともにVelocity 100。矩形で囲むと両方が赤。選択済みの短音の中央をクリックしても両方が選択されたまま。空セルで解除後に長音をクリックすると、D5だけが赤でC5は青。[原版の手順](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md#単独矩形全選択)
- O。391×200 pxのSequence Propertiesで、音名はダッシュ、オクターブ5とVelocity 100は共通。Start TimeはBarとGridがダッシュで、Beat 1とTick 0が共通。End TimeはTick -1、DurationはBar 0・Grid 1・Tick -1が共通。D5単独ではStart 2:1:4:0、End 2:3:1:-1、Duration 0:1:1:-1。[混在表示](../../legacy/windows/docs/analysis/original-gui/figures/sel-28-mixed-note-properties.jpg) · [D5の値](../../legacy/windows/docs/analysis/original-gui/figures/sel-24-lengthen-second-note.jpg)
- L。変更前のReleaseでは矩形選択と選択済み短音の再クリックで2音を保持した。PropertiesはMIDIピッチとDurationを単一の欄で混在と表示し、共通のオクターブやDurationの構成値が見えなかった。[変更前](../../local/evidence/ui-fidelity/UIF-03-04/before-mixed.jpg)

1. 同じ2音を矩形で選択し、音名・オクターブ・VelocityとStart Time／End Time／Durationの共通・混在値を原版と照合する。
2. 選択済みのC5をクリックしても2音を保持し、空セルで解除してD5を単独選択すると編集可能な単独値へ戻ることを確認する。
3. 本体幅1280 ptと900 ptで選択に到達できること、選択操作による保存値の保持を確認する。再配置した入力欄での編集とUndoは別コピーで照合する。

## 実装とReleaseでの照合

Sequence Propertiesに音名、オクターブ、Velocityと、Start Time／End Time／DurationのBar・Beat・Grid・Tick欄を配置した。各欄は共通値を表示し、異なる値だけをダッシュにする。ノート未選択時は全欄を無効表示する。入力とスピンは既存のノート編集・履歴へ接続した。Belongs to Beat、Durationのticks入力、Offset、PChannelはスクロールで到達できる。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-04/mixed-properties-comparison.png) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、Properties 391×200 ptでも照合。UIF-03-03の空Sequenceを複製し、原版の保存記録からC5とD5の2イベントを生成した。4/4、4グリッド、Snap Grid、96 pt／小節、停止中、子窓最大化。[入力生成](../../local/evidence/ui-fidelity/UIF-03-04/prepare.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-04/input.sha256) · [原版の図版](../../local/evidence/ui-fidelity/UIF-03-04/original-selection.jpg)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 2音を矩形選択 | 青かったC5とD5が両方赤になった。Propertiesでは音名がダッシュ、オクターブ5、Velocity 100。Start Timeは「— / 1 / — / 0」、End Timeは「— / — / — / -1」、Durationは「0 / — / 1 / -1」。900 ptでも同じ値を照合した。[2音の赤表示](../../local/evidence/ui-fidelity/UIF-03-04/after-two-notes.jpg) · [混在表示](../../local/evidence/ui-fidelity/UIF-03-04/after-mixed-compact.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-04/narrow-two-notes.jpg) |
| 選択済み短音のクリック | C5の中央をクリックした後もD5は赤く、F11で同じ混在値が出た。[クリック後](../../local/evidence/ui-fidelity/UIF-03-04/after-short-click.jpg) · [Properties](../../local/evidence/ui-fidelity/UIF-03-04/after-short-click-properties.jpg) |
| 空セルから長音だけを選択 | 空セルでは両方が青に戻り、Propertiesのスピンと入力欄が無効になった。D5の中央をクリックするとD5だけが赤。Start 2:1:4:0、End 2:3:1:-1、Duration 0:1:1:-1を表示した。[空セル](../../local/evidence/ui-fidelity/UIF-03-04/after-cleared.jpg) · [D5単独](../../local/evidence/ui-fidelity/UIF-03-04/after-long-only.jpg) · [単独の値](../../local/evidence/ui-fidelity/UIF-03-04/after-long-detail.jpg) |
| 別コピーでの編集 | 2音のVelocityを104に変更。D5単独でDurationのBeatを2、StartのGridを3、EndのTickを-2にし、オクターブと音名でD#6に変更した。保存後の2音はMIDI 60が開始192・長さ191、MIDI 75が開始3456・長さ1726。SMFのNote On／Off時刻は192／383と3456／5182、Velocityは両方104。6回のUndo後に保存すると初期ファイルと全バイト一致した。[編集の検査](../../local/evidence/ui-fidelity/UIF-03-04/verification.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-04/scratch-edited.mid) |

選択だけの操作後にSegmentを上書き保存し、Projectと2文書のSHA-256はすべて一致した。Projectの再保存確認は検証用コピーで見送った。ReleaseビルドとCTest 144件が成功し、候補ZIPの実行ファイルが検証候補と一致した。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-04/accessibility.json) · [独立検査のコード](../../local/evidence/ui-fidelity/UIF-03-04/verify.py) · [CTest](../../local/evidence/ui-fidelity/UIF-03-04/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-04/release-archive.sha256)

### 受入と残差

矩形選択、共通値・混在値、選択済み短音の再クリック、空セルを経た長音の単独選択を受入。End TimeとDurationは近いグリッドを基準に符号付きTickを表示する。Durationは各ノートの開始位置の拍子で分解する。拍子をまたぐDurationとグリッドから遠い位置の原版表示は未観測。Propertiesの既存のタブとmacOSのウィンドウ枠を使い、選択変更後の表示はF11で開き直して確認した。選択表示と保存値、SMFを照合し、実音の聴取は未実施。SEG-05の全15点の確認は[UIF-03-02](ui-fidelity-uif-03-02-2026-11-13.md)に記録した。[原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-04/original.sha256)
