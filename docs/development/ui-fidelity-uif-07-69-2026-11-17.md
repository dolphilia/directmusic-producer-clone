# UIF-07-69 曲線PropertiesのType一覧

## 原版と比較入力

O。図50（1280×752 px）を目視した。選択中のWetDryMixは赤く、モデルレスの `Echo1-WetDryMix Properties` でTypeを開くと、Sine、Logarithmic、Exponential、Instant、Linearが上から並ぶ。Sineが青く選択されている。Properties左上から見た一覧の左上はx=249、y=168付近で、外枠は114×57 px、5行は各約11 px。欄の直下から窓下端を越えて開く。原版でのキー操作は図と本文に記録がない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図50](../../legacy/windows/docs/analysis/original-gui/figures/param-50-curve-types.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [一覧の拡大](../../local/evidence/ui-fidelity/UIF-07-69/original-list.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-69/original.sha256)

D・L。UIF-07-68で保持した幅別Projectをそれぞれ複製し、macOS 15.6.1、Retina 2×のReleaseを個別設定で起動した。File > Open ProjectでSfxAlarmを開いて最大化し、WetDryMixを展開、横ズーム5回でSineを選びF11を押した。修正前も5候補の順序と初期選択、Escの取消しが一致した。Type欄の左端はx=250 ptで、一覧は112×57 pt、選択色は原版資料より暗かった。[比較入力](ui-fidelity-uif-07-68-2026-11-17.md#保存値と判定) · [修正前の一覧](../../local/evidence/ui-fidelity/UIF-07-69/before-list.jpg) · [修正前のEsc後](../../local/evidence/ui-fidelity/UIF-07-69/before-cancel.jpg)

## 配置と開閉

I・L。Type欄の左x=249 pt、上y=149 pt、下の境界の直後y=168 ptに合わせ、幅を114 ptにした。共通の一覧部品は欄の左端と下端を基準に配置する。Macの画像は窓と一覧を個別に採取し、欄の境界と一覧114×57 ptを実測した。両幅で11 ptの5行をスクロールなしで表示し、図に近い青でSineを強調した。字形、枠とフォーカスの描画には差がある。[Typeの配置と色](../../apps/desktop/src/editors/ProducerProperties.cpp#L4202) · [一覧の配置規則](../../apps/desktop/src/appearance/ProducerLook.cpp#L275) · [1280 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-69/wide-mouse-list.jpg) · [900 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-69/narrow-mouse-list.jpg)

L。両幅で矢印ボタンをクリックするとSineを選択した状態で開き、一覧外のクリックで閉じてTypeへ復帰した。F4で開き、下矢印でLogarithmicへ仮移動してEscを押すと、Typeの値とフォーカスがSineに戻った。Option＋下で開き直してSineをクリックすると一覧が閉じた。Propertiesを閉じた後はOption＋右でTimelineが1 tick進んだ。[Logarithmicの仮選択](../../local/evidence/ui-fidelity/UIF-07-69/narrow-preview.jpg) · [Esc後のType](../../local/evidence/ui-fidelity/UIF-07-69/narrow-escape.txt) · [マウスでの確定](../../local/evidence/ui-fidelity/UIF-07-69/narrow-mouse-confirm.txt) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-69/narrow-focus.txt)

## 保存値と判定

L・D。両幅で21ファイルの内容と更新時刻が入力と一致した。RIFFでGroup 1、PChannel 11、Sineの形状ID 16、409〜1688 ticks、27.16049〜75.30865、Waveと埋め込みAudioPath、Project参照20件を照合した。修正して受入。Parameter Control資料の21/33図を目視した。ReleaseビルドとCTest 145件に成功。次は図51のLinear確定直後を照合する。[配置と保存値の検証](../../local/evidence/ui-fidelity/UIF-07-69/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-69/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-69/ctest-release.log)
