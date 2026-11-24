# UIF-03-29 TempoとTimeSigの横スクロール境界

## 原版の根拠と受入条件

原版の図46では、横スクロールバーの溝を押して第12小節付近まで進むと、Tempo行左端に薄い `96.50`、TimeSig行の第12小節線に薄い `4/4` が出る。ルーラーをクリックした時のTransportは `120.00`。第12〜15小節の縦線は画像のx=362、475、587、700で、1小節は平均112.7 px。Bands行の左端に薄い `Band0` があり、図93の別起動時は第1小節第4拍に通常色で表示されている。[原版の本文](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#スクロール境界と保存) · [図46](../../legacy/windows/docs/analysis/original-gui/figures/timed-46-scrolled-ruler.jpg) · [図93](../../legacy/windows/docs/analysis/original-gui/figures/timed-93-restored-segment.jpg)

Macの比較にはUIF-03-28のSegment1を使った。3つのSequence Part、4音、PBendとExpressionの2曲線、3件のTempo、2件のTimeSigを含む。Part 1と両CCレーンを展開し、停止中・子窓最大化・横ズーム100%で比較した。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt。図46と同じく先頭に見える小節線を第12小節に合わせる。受入条件は薄い表示の値と位置、Transportの120.00、小節と分割の寸法、先頭復帰と別起動後の明示イベント、および無変更保存での一致。[比較入力の作成](../../local/evidence/ui-fidelity/UIF-03-29/prepare.py) · [原版資料のハッシュ照合](../../local/evidence/ui-fidelity/UIF-03-29/original-check.log)

## 修正とReleaseでの照合

修正前は薄い `120.00` と `6/8` が表示された。Tempoは直前の画面外の拍から、通常のTempoセルと同じ代表イベントを選ぶようにした。複数件の拍では斜体を使い、薄い文字を時間領域の左端から14 pt内側に描く。TimeSigはトラックの最初のイベントを、最初に見える小節線から3 pt内側に薄く描く。第4小節の `6/8` が左端近くに見える場合は、その明示イベントを通常色で表示する。薄いラベルの選定条件は図46に基づく近似。時刻から有効なTempoと拍子を参照する処理は従来のマップを使う。[Timeline実装](../../apps/desktop/src/editors/Timeline.cpp) · [原版と修正前後の比較](../../local/evidence/ui-fidelity/UIF-03-29/scrolled-comparison.png) · [左端近くの6/8](../../local/evidence/ui-fidelity/UIF-03-29/narrow-leading-meter.jpg)

1280 ptでは溝を1回押して左端が約21606 ticksへ移動した。900 ptでは2回で13824、27648 ticksへ進み、第12小節の先頭が左端に来た。両幅を同じ画像条件に揃えるため、横スクロールバーのアクセシビリティ経由で25820 ticksに合わせ、ルーラーの第12小節内をクリックした。両幅で薄い `96.50` と `4/4`、Transport `120.00`、停止位置12:3:159とOffset 18.651秒を確認した。第12〜15小節の線はx=594、818、1044、1268実ピクセルで、平均112.3 pt／小節。Sequenceと両CCレーンでは128 ticksごとに目盛りがあり、6拍×3分割が揃った。900 ptで `Cycle Tempos` を実行してから同位置のルーラーに戻ると、Tempo行の薄い表示は `120.00` に切り替わった。[通常幅](../../local/evidence/ui-fidelity/UIF-03-29/main-ruler.jpg) · [狭幅の溝クリック2回目](../../local/evidence/ui-fidelity/UIF-03-29/narrow-page2.jpg) · [狭幅](../../local/evidence/ui-fidelity/UIF-03-29/narrow-ruler.jpg) · [Cycle後](../../local/evidence/ui-fidelity/UIF-03-29/narrow-cycled-ruler.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-29/accessibility.json)

両幅でつまみ左側の溝を押して左端を0へ戻した。1280 ptでルーラーの先頭をクリックして保存し、通常終了後に別プロセスで開いた。先頭の `120.00` と `4/4`、第2小節の `96.50`、第4小節の `6/8`、音符と2曲線が復元された。別起動で再び第12小節へ進んだ時も薄いラベルとTransportが一致した。保存したSGPは入力と全バイト一致し、`tetr` は0／4608／4908 ticksに120.00／96.50／120.00、`tims` は0 ticksに4/4・4分割、9216 ticksに6/8・3分割。GUIから書き出したSMFと0〜12288 ticksの48 kHz WAVは前ケースと全バイト一致した。ReleaseビルドとCTest 144件が成功し、候補ZIPの展開検査と実行ファイルの一致を確認した。[原版と別起動後の比較](../../local/evidence/ui-fidelity/UIF-03-29/reopen-comparison.png) · [別起動の第12小節](../../local/evidence/ui-fidelity/UIF-03-29/reopen-ruler.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-29/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-29/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-29/release-archive.sha256)

## 受入と残差

TempoとTimeSigの横スクロール時の表示、ルーラーと各目盛り、先頭復帰、保存・別起動を受入。複数グループのTimeSigや追加の画面外イベントがある場合の原版の選定条件は未観測。薄い文字の字形・濃さとクリック位置に応じたOffsetに小差がある。図46の `Band0` は比較入力にBandsトラックがないため原版の観測を記録し、UIF-05のBands行の照合へ引き継ぐ。今回の音声検証は書き出しWAVまで。
