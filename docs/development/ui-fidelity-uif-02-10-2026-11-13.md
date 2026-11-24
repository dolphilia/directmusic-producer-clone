# UIF-02-10 Segment LengthのMeasuresスピン

## 原版の根拠と受入条件

- O。4/4、Tempo Trackなしの20小節は0:40:000。Measuresに0を入力中は0を表示し、Tab後は1と0:02:000。0から直接OKを押しても1 Bar。9999の4桁目は入らず、上限999と下限1では各方向の矢印を押しても端値を保持。保存値は3072と3068928 ticks。[Lengthの入力と保存](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#length) · [図03](../../legacy/windows/docs/analysis/original-gui/figures/seg-bounds-03-measures-min.jpg) · [図04](../../legacy/windows/docs/analysis/original-gui/figures/seg-bounds-04-measures-max.jpg) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/seg-bounds-05-measures-min-saved.jpg)
- O。506×230 pxのLengthで、Measuresの入力と上下矢印は左端から約150 px、上から67 px、全幅約68 px、高さ16 px。矢印が入力欄の右に接し、上下に並ぶ。[初期画面](../../legacy/windows/docs/analysis/original-gui/figures/seg-bounds-02-length-dialog.jpg)
- L。変更前のReleaseは大きな三角形が上下に並び、9999を入力してTabでも333:18.000を表示した。前ケースと同じ4/4、Tempo Trackなし、20小節・Start Bar 1の合成Projectを使用する。[変更前](../../local/evidence/ui-fidelity/UIF-02-10/before-four-digits.jpg)

1. 数値欄と矢印を一つの枠に見える寸法に揃え、マウスと上下キーで1小節ずつ動くこと、1と999で折り返さないことを確認する。
2. 0→Tab、0→OK、9999の4桁目、2秒／小節の換算を照合する。Cancelは長さを保持し、開始位置を含まない長さは既存の検証で拒否する。
3. 1と999を保存し、別プロセスで値と換算を復元する。以前保存できた999小節超の文書もそのまま開き、無変更確定と保存で長さを保持する。

## 実装とReleaseでの結果

macOS 15.6.1、Retina 2倍。1280 ptの本体と391×200 ptの浮動Propertiesから、506×230 ptのLengthを開いた。Measures欄の左端はx150、y67 pt、幅69 pt、高さ16 pt。16×8 ptの上下ボタンを入力欄の右へ接続した。小さい矢印、立体枠、青い選択背景をLengthの4つの数値欄で共用し、Tabは矢印を飛ばす。換算表示のミリ秒区切りは原版と同じコロン。親のLengthは1小節を`1 Bar`と表示する。[同寸の比較](../../local/evidence/ui-fidelity/UIF-02-10/measures-comparison.png) · [スピンの拡大](../../local/evidence/ui-fidelity/UIF-02-10/spin-detail-comparison.png) · [実装](../../apps/desktop/src/editors/SegmentCreation.cpp)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 通常の増減 | マウスで20→21→20。換算は0:40:000→0:42:000→0:40:000。スピンを押すとMeasuresがフォーカスを受けて値を選択した。[上矢印](../../local/evidence/ui-fidelity/UIF-02-10/mouse-up-21.jpg) · [下矢印](../../local/evidence/ui-fidelity/UIF-02-10/mouse-down-20.jpg) |
| 0と下限 | 0を編集中は0。Tab後は1と0:02:000。下矢印で1を保持し、Up／Downでは1→2→1、さらにDownでも1。0を入力し直して直接OKを押すと`1 Bar`。[0を入力中](../../local/evidence/ui-fidelity/UIF-02-10/zero-draft.jpg) · [Tab後](../../local/evidence/ui-fidelity/UIF-02-10/zero-tab.jpg) · [直接OK](../../local/evidence/ui-fidelity/UIF-02-10/zero-direct-ok.jpg) |
| 4桁目と上限 | 9を4回押しても999。Tab後、上矢印クリック後とも999と33:18:000。Downで998、Upで999、次のUpでも999。Cancel後の保存は1小節と全バイト一致。再度9999を貼り付けても999で止まり、Returnで確定。Undo／Redoで1と999を往復した。[上限](../../local/evidence/ui-fidelity/UIF-02-10/upper-click.jpg) · [貼り付け](../../local/evidence/ui-fidelity/UIF-02-10/max-pasted-four.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-02-10/accessibility.json) |
| 開始位置と既存文書 | Startを999小節目に設定した状態では、0から1小節に縮める候補のOKは無効で、Returnでも閉じなかった。1001小節の合成対照では、上矢印と無変更OK後も1001。下矢印で999を候補にし、Cancelで1001に戻った。無変更確定後の保存は全バイト一致。[短縮不可](../../local/evidence/ui-fidelity/UIF-02-10/protected-start-zero.jpg) · [既存1001小節](../../local/evidence/ui-fidelity/UIF-02-10/existing-large-up.jpg) |
| 900 ptの本体 | Clocktimeに切り替えるとMeasuresのスピンは無効。Secondの上矢印で22→23、換算33:23:000を表示し、Escで元の小節指定に戻った。[本体](../../local/evidence/ui-fidelity/UIF-02-10/narrow-main.jpg) · [Clocktime](../../local/evidence/ui-fidelity/UIF-02-10/narrow-clocktime.jpg) |

## 保存と別起動

`segh`の音楽長は1小節で3072 ticks、999小節で3068928 ticks。Start、Loop、GUID、全トラック、ProjectとSegment2は固定素材と一致した。別プロセスで各SGPを開き、Lengthと換算を復元した。1001小節の対照は固定素材のLength欄だけを3075072 ticksに置換した。[独立検査](../../local/evidence/ui-fidelity/UIF-02-10/verification.json) · [1小節の復元](../../local/evidence/ui-fidelity/UIF-02-10/reopened-one-dialog.jpg) · [999小節の復元](../../local/evidence/ui-fidelity/UIF-02-10/reopened-999-dialog.jpg)

| 別起動した文書 | 48 kHzのCore Audio callbackでの結果 |
| --- | --- |
| 1小節 | Offset 0→2.000秒で自然終了。非無音6,687フレーム。[観測](../../local/evidence/ui-fidelity/UIF-02-10/reopen-one-replay.jsonl) |
| 999小節 | 起動後に検証用の開始位置だけを999小節目へ移した。Offset 1996→1998.000秒、Elapsed 2.000秒で自然終了。音符のない末尾小節のため非無音0フレーム。開始位置の編集は保存前に破棄し、復元元のSGPと一致した。[999小節目の再生](../../local/evidence/ui-fidelity/UIF-02-10/reopened-999-playing.jpg) · [観測](../../local/evidence/ui-fidelity/UIF-02-10/reopen-999-replay.jsonl) |

## 受入と残差

Measuresの寸法・描画、3桁、1〜999小節、換算、Cancel／Undoと保存・別起動を修正して受入。CTest 144件成功。候補ZIPから取り出した実行ファイルは比較に使ったReleaseと一致した。[CTest](../../local/evidence/ui-fidelity/UIF-02-10/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-02-10/release-archive.sha256)

旧文書の1001小節を無変更で保持し、下矢印を押すと999を候補にするのはMac側の判断。原版の0→Tabの画像ではExtension barsにフォーカスが移る。Macでは同欄が無効なためClocktimeへ移り、非選択側の換算も現在の候補に追従する。追加小節、Clocktime固有の入力境界、押下を保持している最中の描画、音響録音・聴取は未照合。[原版とMacのTab後](../../local/evidence/ui-fidelity/UIF-02-10/measures-comparison.png)
