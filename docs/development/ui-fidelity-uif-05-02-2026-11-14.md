# UIF-05-02 Band0の右クリックとBand Properties

## 原版の観測

O。DirectMusic Producer 5.3.0.900の原版2枚を目視した。同じ拍にBand0が1件ある状態で、右クリックメニューはInsertとCycle Bandsが灰色、DeleteとPropertiesが有効。Propertiesは単一のBandタブを持ち、名前はBand0。Start TimeはBar 1・Beat 4・Tick −1、Belongs ToはBar 1・Beat 4。保存値は論理2304・実2303 clocks。[操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#イベント選択時刻と親からの入口) · [原版のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/timed-58-band-menu.jpg) · [原版のProperties](../../legacy/windows/docs/analysis/original-gui/figures/timed-59-band-properties.jpg)

## macOS Release版の修正と照合

L。UIF-05-01のBand Studyのコピーを使い、macOS 15.6.1、Retina 2×、標準ツールバー、停止中、Segment子窓最大化で比較した。修正前のPropertiesは論理・実時刻をticksの縦並びで表示した。修正後は単一のBandタブに名前、Start Timeの3欄、Belongs Toの2欄を配置した。トラックの拍子を使い、拍の直前1 tickは次の拍の −1 として表示する。論理時刻を編集すると拍の黒い選択範囲も移動する。閉じる操作やこの論理時刻編集では、クリックで置いた赤い位置線は同じ位置を保った。[比較素材の生成元](../../local/evidence/ui-fidelity/UIF-05-01/fixture.cpp) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-05-02/baseline-properties.jpg) · [Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

Bands行のメニューはクリック位置を基準にし、共通の枠、間隔、灰色表示を適用した。両幅で項目の並びとInsert／Cycle Bandsの無効、Delete／Propertiesの有効を照合した。原版のCut、Copy、Select All、Delete Track(s)は有効表示。MacではBands行のこれら4項目は無効で、その操作は未実装として残した。ショートカット表記のCut／Copy／Paste／Select AllにはMacのCommandを使う。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-05-02/final-menu-detail.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-05-02/final-narrow-menu-detail.png) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

1280 ptと900 ptで右クリックからPropertiesを開き、Start Time 1／4／−1とBelongs To 1／4を確認した。900 ptでBelongs ToのBeatをスピンで3に変更すると、Start Timeは同じ値で、閉じた後のBand0の黒い範囲は第3拍に移った。F11で同じBand0を開き直し、Beatを4へ復元。Start TimeのTickは矢印キーで−1 → 0 → −1、Belongs Toは1／4を保った。未確定の−8をEscで取り消した。閉じると両幅でBand0の第4拍が選択され、Piano 1とOffset 1.710秒を保持した。Tabでの実フォーカス順は採取したアクセシビリティ情報から確認できなかった。[通常幅のProperties](../../local/evidence/ui-fidelity/UIF-05-02/final-properties.jpg) · [狭幅のProperties](../../local/evidence/ui-fidelity/UIF-05-02/final-narrow-properties.jpg) · [論理時刻を変更した後の選択](../../local/evidence/ui-fidelity/UIF-05-02/final-narrow-moved-selection-detail.png) · [復元後の選択](../../local/evidence/ui-fidelity/UIF-05-02/final-narrow-closed-detail.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-02/ax.json)

GUI保存後のSGPは試験前と全バイト一致し、RIFFの `bd2h` は論理2304・実2303。試験用Projectの再保存は終了確認で破棄し、PROのSHA-256も一致した。Release CTest 145件成功。今回は停止中の照合で、再生、録音、聴取は実施していない。指定したメニュー項目、時刻表示、閉じた後の選択と保存値を修正して受入。[検証結果](../../local/evidence/ui-fidelity/UIF-05-02/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-02/ctest-release.log)
