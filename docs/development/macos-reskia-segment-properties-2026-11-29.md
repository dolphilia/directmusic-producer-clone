# Segment Propertiesのページ枠と入力部品をReskiaで描画

Segment Propertiesの「セグメント」タブで使うページとグループの枠、時刻入力欄のベベル、上下スピン、チェックボックスを `PRODUCER_RESKIA_CONTROLS` の描画切替に接続した。同じクラシック配色、座標、枠幅、入力イベントと履歴を使う。共通実装を使う画面にもこの切替が届くため、他の画面と状態は台帳に沿って照合する。テキスト編集本体の描画は段階5の対象。[共通描画の実装](../../apps/desktop/src/appearance/ProducerLook.cpp) · [残存描画の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 候補と入力

固定JUCEで通常構成とReskia構成のarm64 Releaseをビルドし、CTestは各159件成功した。試作構成のアプリを別のローカルビルド領域に複製し、Reskiaを同梱したバンドル署名を検証した。実行ファイルSHA-256は `4378477f2f1612b00bacf33a95631fb3bc046c274e9ced3f9de7a28e960531d2`。ビルド、署名、コード差分、比較スクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-properties/`。

GUI-02の `local/evidence/gui02-start-length/input/` から `Start Length Proof.pro` とSGP2件を3組複製した。入力 `Segment1.sgp` は `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`、開始は第2小節、長さは21小節のコピー。設定は前回の日本語Properties試験を継承した。実機はEV2785のRetina 2倍、900 pt幅のJUCEメイン窓、Propertiesは画面座標 `(507,155,410,410)` pt。画像、操作前後のAX値、入力ハッシュは `local/reskia-remaining-properties.HEnjT8/{juce,reskia,fallback}/` に保存した。[GUI-02の操作と素材](reconstruction-gui-start-length-2026-11-11.md)

## 実機操作と保存

- 両描画方式でSegment1の「セグメント」タブを開いた。スクリーン座標 `(644,286)` でBarのスピンを600 ms保持中は2、解放後に1回だけ増えて3になった。TabでBeat欄へ移り、2を入力してEscで1へ戻した。無効な埋め込みAudioPath欄をクリックしてもチェック値は0を保持した。
- `(741,308)` のチェックボックスを押下中に撮影してから離し、「メインの拍子を延長」がオンになることを確認した。元の窓へ移ってCommand＋Zでオフ、Shift＋Command＋Zでオンに戻し、Command＋Sで保存した。押下前後、Tab、Esc、Undo／Redoの各段階でAXの値・有効状態・フォーカスが一致した。
- SGPは両方式と強制フォールバックの3試行で全バイト一致。SHA-256は `43bdbca150bfc18af406a313c4296d27d99b9d5a3c3f2a0705fcd66908d2c867`。独立したRIFF解析で `segh` の開始tickが3,072→6,144、フラグが `0x00000000`→`0x02000000` に変わった。他の30リーフともう一方のSegmentは入力と一致した。Projectの差は `filh` の外部参照更新時刻8バイト。別起動後にBar 3、Beat 1、延長オンと無効なAudioPath欄を両方式で確認した。
- `PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` で描画面の生成失敗を再現し、全5種類の描画がJUCEに切り替わったことをログで確認した。同じ画面で同じ編集・Undo／Redo・保存を完了し、対象領域125,800画素はJUCEの基準画像と完全一致した。

## 画素比較と音声

2倍画像のページ背景168,000画素、グループ枠4辺11,996画素、Bar入力枠1,280画素、無効チェックの枠と塗り900画素、押下中の上下スピンを含む領域576画素が一致した。グループ見出しと無効ラベルの文字には輪郭の画素差があり、チェック印は1,024画素の比較領域中54画素が異なった。文字と印の配置、枠の切り欠き、クリックで反応する領域を両方式で確認した。比較領域と数値は `control-pixels.json`。

保存後のBar 3より後には音符がなく、両方式の6,144〜12,288 tickのWAVは無音で全バイト一致した。同じ条件のCore Audio診断は非ゼロ出力を検出しないため、発音の確認には第2小節の音符を含む元入力の独立したコピーを使った。3,072〜6,144 tickの48 kHzステレオWAVは全バイト一致し、SHA-256は `fecfba923b4750cbfc5f18eb95de9bbd1f6d3dd7b1153b8d6dfba0502e202f31`。実機Core Audioは内蔵出力48 kHzで両方式の発音、Stop、再演奏を確認した。ピークは0.0366204、停止後は0で一致した。タイマーで停止した試行の累積出力は54,266／53,754フレームで、512フレームの差があった。`audio/` と `audio-bar2/` にWAV・結果を保持した。
