# Sequence Partの音色ボタン

2026-11-24の変更で、通常モードで未割り当ての場合は左の音色ボタンを無効にした。割り当ての追加には右の鍵盤アイコンの `Insert New Instrument` を使う。[現行動作と確認記録](manual-review-handoff-2026-11-21.md#sequenceの音色ボタンの有効状態)

2026-11-22。修正前のmacOS Releaseでは、左の音色名と右の鍵盤アイコンを1個のボタンに描いていた。両領域の中央を別々にクリックすると、同じBandメニューが開いた。左右を独立したコントロールに分け、1280 ptで音色側41 ptとBand操作側19 ptの連続した領域を照合した。[Timeline実装](../../apps/desktop/src/editors/Timeline.cpp)

左からGM／GSまたは `Other DLS…` を選べる。選択したPartのPChannelと、メニューを開いた時刻のBandを対象にする。割り当てがない場合は確定時に作成する。右の鍵盤アイコンは `Open Band Editor`、`Insert New Instrument`、`Locate Band` を開く。GM／GSとDLSにはBand Propertiesと共通の選択を使う。原版資料には右アイコンのBand操作が記録されている。左の修正は今回の要望に基づく。[原版の右アイコン](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md#楽器メニューから-band0-へ)

- macOS 15.6.1のarm64 Releaseで左右の中央をクリックした。DLS選択の取消しでPChannel 1の `No Instrument` を保持し、左からOrgan 1を選択した。PChannel 2には合成DLSのFixture Toneを割り当て、右からPChannel 2のBand Editorを開いた。
- Projectを保存し、SGPの独立RIFF検査でPChannel 1のProgram 16、PChannel 2のProgram 12とDLS参照を照合した。別プロセスの900 pt幅でも左と右のメニューをクリックして確認した。
- 別プロセスのCore Audio発音検査でDLSは初回3,175フレーム、停止後のPeakは0だった。48 kHzの範囲WAVではPChannel 2の合成波が約882 Hz。実音の録音と聴取は未実施。CTestは全155件成功した。

アプリのハッシュ、クリック結果、試験用Project、WAV、Core AudioとCTestのログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/sequence-part-instrument-2026-11-22/` にある。
