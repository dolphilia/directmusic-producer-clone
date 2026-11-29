# 一括編集・RGBスライダー・警告のクラシック描画

Edit VelocityとQuantizeのグループ枠、ラジオ、チェック、数値欄、ボタンを共通のクラシック部品に揃えた。音符の配色ダイアログではRGBスライダーの丸いつまみを、DLSと同じ直線のレールと角型のつまみにした。トラック内の座標とDLSの配色・寸法を共通の描画関数で使う。保存確認の枠・警告アイコン・本文・ボタン、時計時刻とFileOutputの警告をReskiaの切替に接続した。[一括編集](../../apps/desktop/src/editors/NoteBatchDialog.cpp) · [配色](../../apps/desktop/src/editors/NoteColourDialog.cpp) · [共通スライダー](../../apps/desktop/src/appearance/ProducerLook.cpp#L210) · [保存確認と警告](../../apps/desktop/src/Main.cpp#L779)

両構成のarm64 Releaseを構築し、CTestは通常構成とReskia構成とも159件成功した。署名検証した試験実行ファイルのSHA-256は `34bd5efda1c277b86f1dc869b23bfc35eefd42654f2eddbbca8bd7e3fa1f2497`。ソースのハッシュ、ビルド、CTest、操作スクリプトと比較結果は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-batch-warnings/`、作業コピーとスクリーンショットは `local/reskia-batch-warnings.e1hwsN/` に記録した。AppKit窓で `PRODUCER_RESKIA_CONTROLS=0/1` を切り替えた。

## 一括編集と保存確認

1280 pt・英語・Retina 2倍の実機窓で、`local/evidence/wgui-9ceedcdd/WGUI-11-04/input/` のBatch Studyを個別に複製した。ピアノロールのControl＋LからEdit Velocityを開き、選択音がないとSelected Notesが無効であること、Limit Rangeの下限が上限を超えるとOKが無効であることを両方式で確認した。取消してOffsetに戻り、再度開いてAll Partsの85〜85を確定した。Undo後に保存すると入力SGPと全バイト一致。Redo後はCommand＋Shift＋Sの保存確認でCancelを押すと以前の保存物が維持され、Yes Allでは編集結果が保存された。両方式の保存SGPは全バイト一致し、6音のVelocityだけが85に変わった。SHA-256は `904f9176b53c52aec4016b34ee29d6be39b95fb5a2ad2721de59b10dd01311f8`。実機証拠は `batch-juce/edit/` と `batch-reskia/retry/`。[過去の操作基準](wgui-11-04-2026-11-20.md)

Control＋QでQuantizeを開き、分割リストのキーボード選択を両方式で照合した。最初の試行では分割2と4が混在したため、入力を複製し直し、両側で分割2、All Parts、StartとDuration、Strength 33に揃えた。Undo後のファイルは入力と全バイト一致し、Redoを保存した両方式も全バイト一致した。6音の論理時刻・オフセット・長さが変わり、対象外グループと他のチャンクを保持した。SHA-256は `474704564dfbebd4acc0d8dd606a39d70537478a09683443ee9acf310f2a6540`。別プロセスで両編集を含むProjectを開いた。`batch-events.json` に独立RIFF結果、`division2/edit/` に分割ポップアップ、`replay/reopened/` に別起動の窓と画面を保存した。

Reskiaの通常GUIでグループ枠、ラジオ、チェック、ダイアログボタンとポップアップ、保存確認の背景とボタン・警告アイコン・本文のCPUラスタをログで確認した。一括編集の比較した枠600画素、保存確認の背景5,800画素と押下中の枠864画素は一致した。文字・記号の輪郭とタイトル帯のグラデーションに画素差があり、集計は `pixels.json` に記録した。

保存後のVelocity版とQuantize版をそれぞれ0〜9,216 ticksで書き出し、各素材のWAVが両方式で全バイト一致した。SHA-256はVelocityが `1d6acf53cc297f0a161298b167edd6b894cbadf0d5348794d4b35b9d3f181e46`、Quantizeが `2492a2db94db0fe46eee2b6def50b49b9697e4a14819930d861eecfcae6978bc`。実機のCore Audioは48 kHzで両方式とも発音、停止、再演奏を確認した。ピークはVelocityで0.0209362、Quantizeで0.0153339、停止後は0。タイマーによる累積非ゼロフレームには試行差があった。WAVと診断結果は `replay/audio/{Velocity,Quantize}/` に保存した。

## RGBの入力と復元

1280 pt・英語・Retina 2倍で、前回のPart Studyの入力を別々に複製した。色の詳細を開いて赤を `24` に入力し、Tabで緑 `7B`、青 `5A` を入力した。プレビューとカスタム色が `247B5A` に更新され、確定・保存後の別プロセスで両方式が同じ値を復元した。保存した `ColorStudy.sgp` のSHA-256は両方式で `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016`。新しいレールとつまみの比較領域21,976画素は一致した。入力の選択と文字輪郭には画素差があった。手順は `check-rgb.zsh`、実機証拠は `colour-{juce,reskia}/{edit,reopened}/`。[配色ダイアログの先行検証](macos-reskia-note-colour-2026-11-29.md)

## 時計時刻とFileOutputの警告

900 pt・英語・Retina 2倍のSegment1で、LoopでRepeatを1にしてClock Time Loopingを有効にし、開始欄に `-1` を入力した。両方式でSegment Designerの警告が開き、OKで同じ入力欄へ戻った。Escで入力を取り消し、RepeatとClock Time LoopingをUndoして保存すると、両方式のSGPは入力と全バイト一致した。SHA-256は `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`。警告の背景と本文でReskiaのCPUラスタを記録した。手順は `check-clock-warning.zsh`、証拠は `segment-{juce,reskia}/clock/`。[時計時刻ループの回帰基準](reconstruction-gui-clock-loop-2026-11-12.md)

1280 ptの英語AppKit窓で、`local/evidence/gui06b-file-output/input/` を両方式の作業領域に複製した。出力用の作業ディレクトリに `Stems1.wav` を事前配置し、macOSの保存パネルで `Stems.wav` を選択した。開始時にFileOutputの衝突を警告し、OKの後で開始ボタンを押すと選択先がクリアされ、録音開始が無効になった。`Stems.wav` は作成されず、既存 `Stems1.wav` と入力4文書はハッシュを保持した。Reskiaの通常表示ログで警告の背景と本文のCPUラスタを確認した。`check-file-warning.zsh`、`file-output-{juce,reskia}/collision/` に証拠を保存した。[FileOutputの回帰基準](reconstruction-gui-file-output-2026-11-12.md)

空のDLS Collectionを一時作成し、TreeのInstrumentsからInsert Instrumentを選ぶと、両方式でWaveの追加を案内するDLS Designer警告が出た。OKでTreeに戻り、一時文書を破棄した。Reskiaは警告の背景・本文をCPUラスタで描画した。既存のSGPはハッシュを保持した。`check-dls-warning.zsh`、`segment-{juce,reskia}/dls-warning/` に記録した。[DLS作成の回帰基準](reconstruction-gui-dls-wave-s3-2026-11-12.md)
