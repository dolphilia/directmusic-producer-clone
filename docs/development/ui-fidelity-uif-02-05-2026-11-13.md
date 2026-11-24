# UIF-02-05 浮動Segment Propertiesのタブ見出し

## 原版の根拠と比較条件

- O。Treeの `Segment1.sgp` の内側から `Segment1` のPropertiesを開く。391×200 pxの浮動パネルに、左からSegment／Loop／Info／Boundaryの4タブ。通常タブは上端が約y=40 px、選択タブは約y=38 px、ページとの境目はy=60 px。選択タブの下で横線が途切れ、見出しがページにつながる。見出しにフォーカスがある時だけ、内側に点線が現れる。未選択時の左端はおよそx=9／65／113／161 px。選択時は隣接タブに1〜2 px重なる箇所があり、JPEGの濃淡で境界に幅がある。[全体](../../legacy/windows/docs/analysis/original-gui/figures/seg-info-key-01-segment-properties.jpg) · [Segment見出しのフォーカス](../../legacy/windows/docs/analysis/original-gui/figures/seg-info-key-04-tab-strip-focus.jpg)
- O。Boundaryの見出しで左矢印を押すとInfoを選び、点線枠はInfoの見出しに移る。次のTabでSubjectへ進み、見出しの点線が消える。InfoのクリックでもSubjectから入力できる。逆順も記録されている。[原版の操作順](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md) · [左矢印の直後](../../legacy/windows/docs/analysis/original-gui/figures/seg-info-key-20-left-to-info.jpg) · [Tabの直後](../../legacy/windows/docs/analysis/original-gui/figures/seg-info-key-21-tab-to-subject.jpg)
- MacはmacOS 15.6.1（24G90）、Retina 2倍。UIF-02-04の合成Projectを複製し、停止中に同じTree上の文書を選ぶ。原版は4小節、Macは20小節。比較対象はタブとフォーカスで、窓の標準サイズは410×410 pt（ネイティブタイトルバー込み）。原版に近い小さい窓でも確認する。
- L。変更前のReleaseでは斜めの辺とグラデーションがあり、並びは同じ。Boundaryの見出しから左矢印を押してもBoundaryに留まり、次のTabはSegmentの見出しへ移動した。InfoをクリックするとSubjectへ入れた。

## 受入条件

1. Tree上のSegment文書から開いた浮動Propertiesの4タブで、段差、縁、ページとの接続、通常とフォーカス時の外観を測定する。
2. ポインターでBoundaryを選び、左矢印でInfo見出しへ移り、次のTabでSubjectに入る。逆Tabで選択中の見出しへ戻り、右矢印でBoundaryに戻れる。InfoクリックのSubjectへの移動を保つ。
3. 狭い窓でも4つの見出しとSubjectに到達し、他のSegmentへ切り替えても表示対象が正しい。ファイル行のDesign／Runtimeも開ける。Projectと両Segmentを前後のSHA-256で照合する。

## 実装とReleaseでの結果

Treeの文書行から開く4タブに、選択時の2 ptの段差、1 ptの明暗の縁、ページと続く灰色の面、フォーカス中の点線を描いた。見出しの幅は左から58／48／48／64 pt。Macの窓画像で選択上端はy=37 pt、通常上端は39 pt、ページとの境目は59 pt。右端の濃い縁はx=64／112／160／224 pt。点線はInfo見出しの上辺で22点あり、Subjectへ移ると消えた。比較画像は左から原版、修正前、修正後。上からSegment、左矢印後、Tab後の状態。[比較画像](../../local/evidence/ui-fidelity/UIF-02-05/tab-comparison.png) · [描画とタブの入力](../../apps/desktop/src/editors/ProducerProperties.cpp#L79)

タブ列では選択中の見出しを1つのTab停止点にした。途中ビルドでは左矢印でInfoへ移れたが、次のTabはJUCEの見出し列内で循環した。タブ列のアクセシビリティ上のグループを保ちつつ、キーボードの巡回をページ内の欄まで通した。矢印は列の両端で止める。Infoをクリックした場合は従来どおりSubjectをフォーカスする。[途中の操作と最終結果の記録](../../local/evidence/ui-fidelity/UIF-02-05/accessibility.json)

| 操作 | 最終Releaseの観測（L） |
| --- | --- |
| 410×410 ptの浮動窓 | Boundaryクリック → 左矢印でInfo見出し → TabでSubject → Shift+TabでInfo見出し → 右矢印でBoundary。InfoクリックでもSubjectに入った。Info見出しから左矢印でLoop、Segmentへ進み、それぞれの内容と見出しに切り替わった。[Info見出し](../../local/evidence/ui-fidelity/UIF-02-05/final-left.jpg) · [Subject](../../local/evidence/ui-fidelity/UIF-02-05/final-tab.jpg) · [Loop](../../local/evidence/ui-fidelity/UIF-02-05/final-loop.jpg) |
| 391×200 ptの浮動窓 | 4つの見出しを同じ位置に表示。Boundaryから左矢印でInfo、次のTabでSubjectに入った。内容の縦スクロールバーが表示された。[Info見出し](../../local/evidence/ui-fidelity/UIF-02-05/final-small-left.jpg) · [Subject](../../local/evidence/ui-fidelity/UIF-02-05/final-small-tab.jpg) |
| 900 ptの本体で2文書とファイル行 | Segment1.sgpのDesignは入力SGP、Runtimeは未生成のSegment1.sgtを表示。TreeでSegment2の文書行を選ぶとTransportとPropertiesがSegment2へ移り、391×200 ptでBoundaryからSubjectに到達した。[Design](../../local/evidence/ui-fidelity/UIF-02-05/final-file-design.jpg) · [Runtime](../../local/evidence/ui-fidelity/UIF-02-05/final-file-runtime.jpg) · [Segment2のSubject](../../local/evidence/ui-fidelity/UIF-02-05/final-peer-tab.jpg) |

最終ReleaseのビルドとCTest 144件が成功した。Projectと2つのSegmentのSHA-256は前後で一致した。比較に使ったReleaseをZIPに保存し、アーカイブ内の実行ファイルのSHA-256も照合した。[測定値と操作結果](../../local/evidence/ui-fidelity/UIF-02-05/verification.json) · [照合手順](../../local/evidence/ui-fidelity/UIF-02-05/verify.py) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-02-05/final-release.sha256) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-02-05/input.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-02-05/ctest-final-release.log)

Treeの文書行から開く4タブを受け入れた。色と文字は原版画像からの近似で、タブの端での矢印動作はMac側の判断。ページ内の各入力欄の寸法とTab順は後続の照合に残す。次のUIF-02-06はBoundaryのTimingで、Quick ResponseとAfter Prepare Timeを選ぶラジオ2択を扱う。[次の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-10-boundary-prepare-time.md)

## SEG-10の画像確認

本文と全47枚を掲載順に確認した。図2・4・13・19〜21は見出しを拡大して形状とフォーカスを照合した。GUIDの重複は同じプロセス内で保存まで観測されており、別起動で2件を同時に開く挙動は未観測。初回はSegmentDesignerの例外で終了し、同じ素材を再起動後に表示できた。[一覧1〜9](../../local/evidence/ui-fidelity/UIF-02-05/original-contact-1.jpg) · [10〜18](../../local/evidence/ui-fidelity/UIF-02-05/original-contact-10.jpg) · [19〜27](../../local/evidence/ui-fidelity/UIF-02-05/original-contact-19.jpg) · [28〜36](../../local/evidence/ui-fidelity/UIF-02-05/original-contact-28.jpg) · [37〜45](../../local/evidence/ui-fidelity/UIF-02-05/original-contact-37.jpg) · [46〜47](../../local/evidence/ui-fidelity/UIF-02-05/original-contact-46.jpg) · [原版資料と画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-05/original.sha256)

| 原版画像（O） | 読み取った状態 | 照合先 |
| --- | --- | --- |
| `seg-info-key-01-segment-properties.jpg` | TreeでSegment1を選択し、4タブの浮動窓を表示 | UIF-02-05 |
| `seg-info-key-02-length-focus.jpg` | Nameの次に4 Barsの点線 | UIF-02-05、UIF-03 |
| `seg-info-key-03-start-bar-focus.jpg` | Lengthの次にStartのBarの数値を選択 | UIF-03 |
| `seg-info-key-04-tab-strip-focus.jpg` | 最後のチェック欄からSegment見出しへ戻る | UIF-02-05 |
| `seg-info-key-05-loop-zero-clock-check.jpg` | Repeat 0で無効の端点を飛ばし、時計時刻のチェックへ | UIF-02 |
| `seg-info-key-06-loop-start-focus.jpg` | Repeat 1、音楽時刻でLoop StartのBarへ | UIF-03 |
| `seg-info-key-07-loop-end-tick-focus.jpg` | Loop EndのTickが選択される | UIF-03 |
| `seg-info-key-08-loop-reset-focus.jpg` | Loop Endの次にResetボタンの点線 | UIF-03 |
| `seg-info-key-09-clock-start-focus.jpg` | Clock Timeをオンにするとミリ秒Startが有効 | UIF-03 |
| `seg-info-key-10-clock-end-focus.jpg` | ミリ秒Endにフォーカス。音楽時刻は無効 | UIF-03 |
| `seg-info-key-11-loop-infinite.jpg` | InfiniteオンでRepeat数値が無効 | UIF-02、UIF-03 |
| `seg-info-key-12-loop-infinite-off.jpg` | Infiniteオフで直前のRepeat 1へ戻る | UIF-02、UIF-03 |
| `seg-info-key-13-info-subject.jpg` | Infoを選択するとSubjectにフォーカス | UIF-02-05 |
| `seg-info-key-14-info-information.jpg` | 第4 Versionの次は複数行のInformation | UIF-03 |
| `seg-info-key-15-info-guid-button.jpg` | Informationの次にEdit GUIDの点線 | UIF-03 |
| `seg-info-key-16-boundary-marker.jpg` | ImmediateではStart at next markerが先頭 | UIF-02、UIF-04 |
| `seg-info-key-17-boundary-hidden-cutoff.jpg` | コンボの次は下端に見切れたCut Offの第3選択肢 | UIF-02、UIF-04 |
| `seg-info-key-18-boundary-hidden-timing.jpg` | 次は見切れたAfter Prepare Time | UIF-02、UIF-04 |
| `seg-info-key-19-boundary-align-group.jpg` | Align to Barlineで右側のat any Timeにフォーカス | UIF-02-05、UIF-04 |
| `seg-info-key-20-left-to-info.jpg` | Boundaryから左矢印でInfo見出し。点線あり | UIF-02-05 |
| `seg-info-key-21-tab-to-subject.jpg` | 次のTabでSubjectへ。見出しの点線が消える | UIF-02-05 |
| `seg-info-key-22-guid-initial.jpg` | 現在のGUIDを波括弧付き大文字で表示。OK無効 | UIF-03 |
| `seg-info-key-23-guid-empty.jpg` | 空欄でOK無効 | UIF-03 |
| `seg-info-key-24-guid-bad-hex.jpg` | Gを含む入力でOK無効 | UIF-03 |
| `seg-info-key-25-guid-unbraced.jpg` | 波括弧を省くとOK無効 | UIF-03 |
| `seg-info-key-26-guid-lower.jpg` | 別のGUIDを小文字で入力するとOK有効 | UIF-03 |
| `seg-info-key-27-guid-same.jpg` | 現在のGUIDを小文字にしてもOK無効 | UIF-03 |
| `seg-info-key-28-guid-null.jpg` | 全ゼロでOK有効。画面の確認まで | UIF-03 |
| `seg-info-key-29-guid-invalid-enter.jpg` | 不正な桁数でEnterを押してもダイアログが残る | UIF-03 |
| `seg-info-key-30-guid-tab-create.jpg` | 有効な入力からTabでCreate New GUIDに点線 | UIF-02、UIF-03 |
| `seg-info-key-31-guid-tab-ok.jpg` | 次のTabは右端のOK | UIF-02、UIF-03 |
| `seg-info-key-32-guid-tab-cancel.jpg` | 次のTabは中央のCancel | UIF-02、UIF-03 |
| `seg-info-key-33-guid-tab-edit.jpg` | Tabで入力欄へ戻り、文字列を全選択 | UIF-03 |
| `seg-info-key-34-guid-escaped.jpg` | Escapeで閉じ、開き直すと元のGUID | UIF-03 |
| `seg-info-key-35-peer-guid.jpg` | PeerSegmentのGUIDを表示 | UIF-03 |
| `seg-info-key-36-duplicate-input.jpg` | PeerSegmentの値をSegment1に入力してOK有効 | UIF-03 |
| `seg-info-key-37-duplicate-saved.jpg` | 保存して開き直しても重複GUIDを表示 | UIF-03 |
| `seg-info-key-38-guid-generated-cancel.jpg` | Create New GUIDで新規値を生成し取消しへ | UIF-03 |
| `seg-info-key-39-guid-generated-cancelled.jpg` | 開き直すと生成前のGUID | UIF-03 |
| `seg-info-key-40-guid-generated-final.jpg` | 2回目に生成したGUIDを確定する前 | UIF-03 |
| `seg-info-key-41-version-revision.jpg` | 第4欄へ65535を入力すると表示は6553 | UIF-03 |
| `seg-info-key-42-info-complete.jpg` | 日本語のSubject／Authorと2行のInformation | UIF-03 |
| `seg-info-key-43-info-reloaded.jpg` | 別起動後に同じ文字列とVersionを表示 | UIF-03 |
| `seg-info-key-44-guid-reloaded.jpg` | 別起動後に生成GUIDを表示。OKは無効 | UIF-03 |
| `seg-info-key-45-initial-load-fault.jpg` | 初回起動時に子エディターが白い。直後に異常終了 | UIF-09 |
| `seg-info-key-46-loaded-after-restart.jpg` | 同じ素材を別起動で開くとTimelineを表示 | UIF-09 |
| `seg-info-key-47-final-view.jpg` | Projectを閉じ、Viewの標準4項目を表示 | UIF-01 |
