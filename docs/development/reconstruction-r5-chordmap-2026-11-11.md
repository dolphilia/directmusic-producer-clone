# R5 ChordMap・SignPost とコード進行の生成

## 操作

1. `File → New Files → ChordMap` で ChordMap を作る。Chord Palette からコードを選び `Add Chord` で節点を置く。節点をドラッグすると配置を保存できる。Chord ページでは名前・フラグ・SubChord の各レイヤー、Palette ページでは固定ルートの各レイヤーを編集する。
2. Connections ページで始点と接続先を選び、重みと最小／最大拍数を設定する。`Add Connection` は設定した値で接続を作り、`Apply` は選択した接続に反映する。SignPosts ページで節点から SignPost のコードを作り、グループを設定する。選択中の節点からカデンツを2件まで追加できる。
3. Segment で `Edit → Insert → Track → SignPost` を選ぶ。ストリップ上をダブルクリックして SignPost を置き、Properties でグループ A〜F／1〜7 とカデンツ指定を編集する。ドラッグで小節単位に移動できる。
4. `Edit → Compose Chords…` で SignPost Track、Project 内の ChordMap、seed を選ぶ。生成したコードは同じ Track Groups の先頭 Chord Track に書く。該当する Track がなければ新設する。全体を1回の Undo で戻せる。Group 1 の結果は Primary の Chord Track を参照する Pattern／Motif 試聴で使える。

## 形式と生成規則

- **D／L**。ChordMap は `DMPR` の `perh`、`chdt`、`chpl`、`cmap`、`spsq` を読み書きする。パレットは低い C からの24ルートと4レイヤーで初期化する。Chord 名は旧版で使用する `INAM` と SDK に記載された `UNAM` を読める。節点・パレット・SignPost が共有する SubChord は編集した参照だけを付け替え、完全に一致するレコードがあれば再利用する。延長レコードと未知チャンクを保持する。[DirectX 9 SDK の Chordmap Form](https://documentation.help/DirectMusic/chordmapform.htm)・[旧 Windows の ChordMap 実装](../../legacy/windows/src/producer/chordmap.cpp)
- **I**。Mac の節点座標は ID をキーに追加チャンク `mcxy` に保存する。旧版の `ceed` は生データとして保持する。旧版の座標を Mac に反映する処理と、Mac の構造編集後の `ceed` の再生成は今後の調査項目。
- **D／L／I**。Segment の SignPost は Track class `F17E8672-C3B4-11D1-870B-00600893B1BD` と `sgnp` のレコードを使う。ストリップの位置は Track Groups に対応する Time Sig Track から小節頭に揃える。マーカーのグループとカデンツは別々に編集できる。既存レコードの延長バイトは移動・編集時にも保持する。[DMUS_IO_SIGNPOST](https://documentation.help/DirectMusic/dmusiosignpost.htm)・[旧 Windows の SignPost 実装](../../legacy/windows/src/producer/signpost.cpp)
- **D／I**。Segment のマーカーと ChordMap の SignPost はグループが交差し、和声が一致する節点で結び付ける。各接続の拍数範囲を使い、後続の全 SignPost に届く候補から重みに応じて選ぶ。重み0は選択から外す。カデンツはマーカー直前に1コード1拍で配置する。接続が足りない場合は理由を表示し、Segment は変更しない。実装した規則は資料に基づく近似。[Chordmaps](https://documentation.help/DirectMusic/chordmaps.htm)・[Track Composition](https://documentation.help/DirectMusic/trackcomposition.htm)
- **I**。現段階は Project 内の ChordMap をダイアログで指定し、生成済み Chord Track を保存する。Segment の時刻付き ChordMap 参照、生成 seed・規則版の永続化、StylePlayer での Pattern／Groove 選択と自動再生成は後続。

## 検証

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各85件、core ASan／UBSan 84件。

- `chord_map_graph` で24パレット、共有レコードの分離、節点・接続・カデンツ、拡張バイト、Undo／Redo を確認した。`signpost_track` で Group 2 の3/8拍子への小節スナップ、カデンツビット、移動・削除、延長レコードを確認した。`chord_map_compose` で重みの高い行き止まりを避けること、複数の経路を seed で選べること、カデンツの位置、同じ seed での同一バイト、生成後に再読込した和声から MIDI 音高を引けることを検査した。
- Release GUI で `C to G` の ChordMap を新規作成した。C→G の接続は重み75・4拍で、G をドラッグ移動した。SignPost は C を Group 1、G を Group 2 とし、G の直前に C のカデンツを設定した。seed 52 で生成した Segment は tick 0 の C、2304 の C カデンツ、3072 の G を持つ。Project 保存後に別プロセスで開き、接続・拍数・G のルートを復元した。独立した RIFF 解析で `mcxy` の座標、接続、SignPost、生成イベント、Project の参照を照合した。最終 Release ビルドのライブラリで保存済みデータから再生成し、Segment のバイト列が一致することを確認した。
- 同じ Pattern を生成した C と再読込後の G から試聴した。48 kHz の Core Audio callback のピークは C が `0.0269951`、G が `0.0741122`。MIDI 60／67 に別々の DLS Region を割り当てた合成素材からの独立計算と一致した。Style と DLS ファイルは SHA-256 一致。証拠は `local/evidence/r5-chordmap/`。スピーカーの録音・聴取と Windows 原版の動的比較は未実施。
