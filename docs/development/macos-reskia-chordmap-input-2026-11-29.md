# Chordmap Propertiesの名前欄

浮動Chordmap PropertiesのChordmap Name欄を共通のReskia文字描画に接続した。名前の検証、Returnとフォーカス移動での確定、Escでの取消しは既存の処理を使う。[名前欄の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L1044) · [移行前の操作](macos-reskia-style-input-2026-11-29.md#次に着手するchordmap-properties)

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功した。署名を検証したZIPのSHA-256は `9c4d915efffe1783706fe754426f5a636a9ffa033a70e64cfd4a32f1d50e478a`、展開した実行ファイルは `4200555714dfe1b8b3cd7e82effc8eaadbc28c3d22bfe82615fe41bb6ab5cb7a`。候補、ソース、入力のハッシュと各試行の証拠は外部ディスクの `scratch/reskia-chordmap-input.KotJeH/` に保管した。

## 通常操作と保存

英語、1280 pt、Retina 2倍で同じ展開候補を使い、`Chord Edit.pro` を方式ごとに複製した。Treeで `C to G.cdp` を開き、F11でChordmap Propertiesを表示した。名前欄に `Chordmap Paint Probe` を仮入力し、選択と右矢印での移動を採取した。Escで元の `C to G` に戻り、全素材のハッシュが一致した。

`Return Map` をReturnで確定・保存した。保存でメイン窓が前面に出るため、Treeから再選択してPropertiesを開いた。続いて `Focus Map` を入力し、TabでFixedへ移った時点でPropertiesのタイトルも更新された。両変更を順にUndo／Redoして保存し、別起動のChordmap Propertiesで `Focus Map` とFixedの選択を確認した。各状態のAXの値・矩形・有効状態とTab移動先は両方式で一致した。

2倍の名前欄8,024画素のうち、選択時に1,370画素が異なった。見た目の差は主に文字の輪郭と枠の描線にあり、枠と選択領域の位置は一致した。通常試行の実行ログには対象欄のReskia描画とAppKitバッキングへの出力があり、観測したJUCE描画・再描画・合成は各0件だった。証拠は `{legacy,direct}-verified/`、`controls.diff`、`pixels.json` と名前欄の切り抜き画像。

独立したRIFF読み取りで、両方式の二つの保存CDPは全バイト一致した。元の入力に対して変更されたのは `perh` の名前領域40バイトだけで、節点・接続・和声とGUIDを保持した。最後の保存CDPのSHA-256は `1d2877b79dbc8e2883531d82414b38959f629d75d8d848a6d79e9de6bba032d6`。Projectの差分は当該項目の `nnam` と実ファイルの日時・サイズを記録する `filh` の部分に限られた。独立検査は `verify.py`、操作の各段階は `*verified/edit/*.cdp`。

## 展開候補の回帰

同じ展開候補で初回の描画面作成を強制的に失敗させた。JUCEへの明示的な切替は1回で、同一プロセスでReskiaバッキングに復帰した。復帰後に通常試行と同じ2件の改名、Undo／Redo、保存を行い、別起動で名前を照合した。保存CDPは通常試行と一致した。`recovery-events.txt`、`direct-recovery/`、`verified.json` を参照。

展開候補の範囲WAV 9ケースを両方式で再実行した。ChordmapとStyleを使うS4の内蔵Pattern・外部Style Trackを含む全18本が先行候補と全バイト一致し、素材は前後で一致した。これは音声書き出しの回帰で、今回編集した名前欄は和声と再生経路を変更しない。WAVのハッシュと条件は `integrated-audio/comparison.json`。

## 次に着手するLyric Properties

同じ展開候補で `Event Track Study.pro` の `Segment1` を開き、Lyric行の第2小節第2拍を選んでF11を押した。Lyric Textに `Lyric Paint Probe` を入力・選択し、Escで `歌詞 A` に戻した。全素材のハッシュは操作前後で一致した。再現手順、画像、AXとハッシュは `lyric-next/`。次に [Lyric Text](../../apps/desktop/src/editors/ProducerProperties.cpp#L1255) を共通の文字描画に接続し、同じ拍にある2件をCycleしながら本文の確定、Undo／Redo、保存・別起動と再生時の通知を照合する。
