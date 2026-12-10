# 音色の選び方

**Program** は1つのSlotに割り当てる演奏用の音色です。**Multi** はSlotの構成と音色、ミキサー、エフェクトなどラック全体の状態です。

## 同じパートをBandとSequenceから編集する

- **Bandから**。SegmentのBands行で該当Bandをダブルクリックします。Bandの一覧でPChannelを選び、右クリック → **HALion Programs…** を選びます。楽器欄の **Choose Instrument** メニューからも開けます。
- **Sequenceから**。編集したい小節へカーソルを移動します。該当Sequence Partの楽器欄 **音色を選択**（Choose Instrument）→ **HALion Programs…** を選びます。編集位置で有効な、トラックグループとPChannelが一致するBandに反映されます。再生中は画面に表示されている演奏位置が使われるため、目的のBandを選びやすいように停止して編集します。

| Sequenceの編集位置 | 例のPChannel 1に反映する先 |
| --- | --- |
| 第1小節。グループ1 | 曲頭のBand |
| 第3小節。グループ1に次のBandがある | 第3小節のBand |
| 第3小節。別グループにだけ次のBandがある | グループ1で引き続き有効なBand |

迷ったらSequence PartのBand操作メニューで **Open Band Editor** または **Locate Band** を使います。音色を選び、**Choose** を押して確定します。鍵盤で試聴するか、該当小節を再生します。閉じる前に **Cancel** を押せば選択を取り消せます。確定後は **編集 → 元に戻す／やり直す** でBandの変更を戻せます。[Band子窓の操作](../../development/reconstruction-gui-band-editor-2026-11-12.md) · [HALionブラウザーの確認](../../development/halion-band-program-browser-2026-12-07.md)

## 割り当てを確定する前に試聴する

再生を停止し、ブラウザーで音色を選んで **Audition** を押します。短いフレーズが鳴ります。試聴が有効な間は、別の行を選ぶと直前の読み込みや試聴を中止し、選び直した音色を試聴します。**Stop Audition**、**Cancel**、Esc、ウインドウの閉じるボタンで止められます。別のProjectへ切り替えると、前のProjectの試聴と読込要求も取り消します。Bandに反映するには **Choose** を押します。[Project切替の検証](../../development/halion-expansion-project-switch-relink-2026-12-08.md)

試聴は演奏用とは別に一時的にコピーしたMultiで行うため、最初の準備には時間がかかることがあります。選べるSlotがすべて演奏や切り替えに使われているときは、理由が表示されます。**Choose** は引き続き使えます。SonicでGM音色を試聴するときは、GM Modeにして番号と音色名を登録してください。[Sonicの設定](sonic.md) · [試聴の実機照合](../../development/halion-expansion-browser-audition-2026-12-08.md)

## Sequenceに名前付きの奏法を置く

1. Sequenceパートを展開し、奏法を登録したい音色が有効な位置で **音色セットの操作 → シーケンスの奏法…** を開きます。
2. 奏法名を入力して、音色側が受け付ける **Key switch**、**Hold key**、**MIDI CC** のいずれかと、キーまたはCCの番号、値を指定します。**Register Mapping** で登録します。MIDIキーはノート名ではなく0〜127のノート番号を使います。
3. 奏法を選び、**Position** に位置を指定して **Place Articulation** を押します。保持型のキーを別の位置で離す場合は **Place Key Release** を使います。**Apply** で編集を確定し、Segmentを保存します。

**Different Program** は、その位置でBandの音色と登録済みの音色が異なることを示します。同じ時刻にBand切り替えと演奏ノートがあると、切替先に合う奏法をノートの前に適用します。両製品の工場音色 **Harpsichord Key Switch** では、MIDIキー22と24で異なる奏法を選べます。各音色で使えるキーやCCは、音源のエディターで確認してください。[両製品の検証](../../development/halion-expansion-sequence-articulations-2026-12-08.md)

## Sequenceの音符ごとに音量とパンを変える

1. 音符を右クリックして **ノートエクスプレッション…** を開きます。同じ音高で重なった音符は **Note** から選びます。
2. **Offset** に音符の先頭からの位置を入力します。音符の時間形式に応じてtickまたはmsを使います。**Volume** は0〜400%で100%が基準の音量、**Pan** は−100が左、0が中央、100が右です。
3. **Add Point** で変化点を追加し、**Apply** を押してSegmentを保存します。点を修正するときは行を選び、**Update Point** または **Delete Point** を使います。

標準音源にHALion 7またはHALion Sonic 7を選んだ場合、点の位置で対象の音符にだけ値が適用されます。途中からの再生やループの折り返しでは、その位置までの値を復元します。全区間・範囲WAVにも反映されます。パート全体の音量・パンを変えるときは、ミキサーやCCレーンを使います。[Note Expressionの実機照合](../../development/halion-expansion-note-expression-2026-12-08.md) · [パートの音量とパン](mix.md)

## インストール済みの工場音色を探す

ブラウザーを開くと、Steinberg MediaBayに登録された、現在の音源に対応するライブラリを読み込みます。**All Libraries** でライブラリを絞り込めます。追加コンテンツがMediaBayに反映されたら、ブラウザーの **Refresh Library List** で一覧を更新します。

| やりたいこと | 検索や絞り込み |
| --- | --- |
| GMピアノを探す | **GM** を選び、検索語 **[GM 001]** と **Category → Piano**、**Sub Category → A. Piano** を組み合わせる |
| ドラムを探す | PChannel 10で **[GM 129] Stereo GM Kit** を検索する |
| GM外のオルガンを探す | **Programs** で **All Bars** を検索し、**Library** 列の **Model C** を確認する |
| 曲調で探す | **Style → Electronica/Dance** と **Sub Style → Funky House** を選び、例えば **Bounce House 01** を検索する |
| 同名の音色を区別する | **Big Hybrid String** のように複数行ある場合は **Library** 列を見て、使いたい方を選ぶ |

工場音色はライブラリとMediaBayの識別子を含めて保存されます。表示名が同じProgramでも、ライブラリが違えば別の音色として扱われます。Sonicでも、HALion Sonic／Sonic SE向けの工場Programを選べます。試聴・再生時の準備には、同じMacにHALion 7が必要です。[Sonicの設定](sonic.md)

## 使用中の音色・最近使った音色・お気に入り

検索欄の右で、**Used in Project**、**Recent**、**Favorites** を選べます。どの一覧でも検索語とCategory／Styleなどを組み合わせて絞り込めます。

- **Used in Project** はBandなどに音色参照が保存されているProgramを表示します。
- **Recent** は **Choose** などで確定したProgramを新しい順に最大32件表示します。
- **Favorites** に追加するには音色の行を選び、**Add to Favorites** を押します。登録解除は **Remove from Favorites** です。

最近とお気に入りは利用者設定に保存され、HALion 7とSonic 7で別々に管理されます。お気に入りへの追加や解除は、Bandの音色選択とは独立してその場で適用されます。[ブラウザーの実装と照合](../../development/halion-expansion-browser-collections-2026-12-08.md)

## 単体ProgramとMulti

- 単体の音色を使うときは、音色ブラウザーの **Open Preset File…** から、使う製品で保存した単体の **.vstpreset** を選びます。ファイルを開くとブラウザーの行に表示され、**Audition** で確認してから **Choose** で確定できます。移動や改名後に **Missing** が出た場合も、同じ操作で新しい場所を選び直します。
- 全体を読み書きするときは、停止中に **アドイン → プラグイン音源… → Default** を選び、**Load Multi…** または **Save Multi As…** を使います。Band参照を多用するHALion 7の曲では、曲のMultiを読み込んだ後にB1のProducer用ローダーが残っていることを確認します。[保存・移行・書き出し](save-export.md)
