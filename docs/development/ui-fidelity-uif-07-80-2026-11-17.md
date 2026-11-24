# UIF-07-80 Project再読込直後の展開状態

## 原版と比較条件

O。図79（1280×752 px）と操作記録を照合した。保存したProjectを開き直した後、Treeの論理SfxAlarmが選択され、子にAudiopathが見える。最大化したSfxAlarmでは停止・Offset 0の状態で、上の空のFeedback、下のWetDryMixが各82 pxの展開行になっている。WetDryMixには未選択の青い右上がりの曲線が1本あり、両行の右上にマイナスがある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図79](../../legacy/windows/docs/analysis/original-gui/figures/param-79-load-alarm-file.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#2つのパラメーターと再読込) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-80/original.sha256)

D・L。UIF-07-79で展開状態を保存した幅別Projectを独立したケース用コピーにした。macOS 15.6.1、Retina 2×のReleaseを幅別の新規プロセス・空のUI設定で起動し、File > Open Projectで各コピーをパス指定した。Projectを開いた時点ではTreeだけが表示された。ファイルの枝を開き、論理SfxAlarmをダブルクリックして表示直後を採取した。両幅で子窓の初期サイズのまま、上が空のFeedback、下が青いWetDryMixとして展開された。Parameter Controlの開閉ボタンと曲線には触れていない。[保存済み比較入力の来歴](ui-fidelity-uif-07-79-2026-11-17.md#保存値と判定) · [1280 ptの初回表示](../../local/evidence/ui-fidelity/UIF-07-80/wide-initial-detail.png) · [900 ptの初回表示](../../local/evidence/ui-fidelity/UIF-07-80/narrow-initial-detail.png) · [900 ptのファイル選択](../../local/evidence/ui-fidelity/UIF-07-80/narrow-file-selection.txt)

## 展開表示と判定

L。図79と比べるため子窓を最大化し、横ズームを5回押した。Timelineにフォーカスがある状態と、論理SfxAlarmをクリックしてTreeに移した状態を採取した。両幅で停止位置は0 ticks、行境界はRetina画像のy=496、660、824、行高は82 ptずつ。右上のマイナス2個と青い塗りを確認した。青い上辺の直線からの差は比較時に最大0.65 Retina px。Macの初回子窓サイズ、横倍率、TreeのWave Track 1行、青い曲線の外枠の描画には図79との差がある。[1280 ptのTree選択](../../local/evidence/ui-fidelity/UIF-07-80/wide-tree-focus-detail.png) · [900 ptのTree選択](../../local/evidence/ui-fidelity/UIF-07-80/narrow-tree-focus-detail.png) · [比較時のアクセシビリティ出力](../../local/evidence/ui-fidelity/UIF-07-80/narrow-tree-focus.txt)

L・D。SGPの `pcdv` は展開値1、Feedbackには曲線が0本、WetDryMixには409〜1940 ticks、`24.69135284423828 → 58.02469253540039`、Linearの1本がある。保存せず終了し、幅別コピー42ファイルと複製元42ファイルの内容・更新時刻、Project参照20件を確認した。[展開値の読み取り](../../modules/formats/src/param_control.cpp#L71) · [行への反映](../../apps/desktop/src/editors/Timeline.cpp#L2664) · [RIFF・画像・参照の検証](../../local/evidence/ui-fidelity/UIF-07-80/verification.json)

L。再読込後のPlay From Startは両幅で48 kHzのCore Audio callbackにWaveを70,235フレーム生成し、欠落0件で約1.463秒で自然終了した。Echoの自動化は現行再生で未対応と通知された。現行実装で受入。Parameter Control資料の32/33図を目視した。Release CTest 145件成功。[再生中の通知](../../local/evidence/ui-fidelity/UIF-07-80/narrow-play.txt) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-07-80/narrow-run-monitor.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-80/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-80/ctest-release.log)
