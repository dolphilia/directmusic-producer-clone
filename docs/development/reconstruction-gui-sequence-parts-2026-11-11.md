# GUI-03 TimelineのヘッダーとSequence Part

2026-11-11 JST。Windowsで記録された原版5.3.0.900のSEG-04・05・06（O）を、Apple M1 Pro・macOS 15.6.1のRelease（L）と照合した。原版のTimeSig選択、ルーラー範囲、Partの同時展開と、折りたたみ時の短線表示を参照した。[ヘッダー](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md) · [選択](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md) · [Sequence Part](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md)

## 実装

- Sequence PartをトラックとPChannelで識別する。1本のSequenceに複数のPChannelを持つ文書は、保存データを保持したまま複数のPartとして表示する。Partごとに展開・折りたたみ、鍵盤の縦位置、表示するコントローラーを管理する。折りたたむと音符を細い線で表示する。選択中の音符は赤、その他は青。PChannel 10相当の鍵盤には打楽器名を表示する。[Timeline](../../apps/desktop/src/editors/Timeline.cpp)
- 各ロールのクリック・入力をそのPartへ配送する。範囲コピー・削除、貼付けのOverwrite、全選択は選んだPChannelの範囲で作用する。Timelineの貼付け先PChannelには選んだPartの値を使う。TimeSigとTempoのヘッダー選択はPropertiesのTrackページに届く。ルーラーをドラッグするとルーラー上だけで範囲が反転し、ロールの空セルを選ぶとロールが淡黄色になる。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [範囲編集](../../modules/formats/src/segment_edit.cpp)
- Add Sequence Part(s)は未使用のPChannelを提案し、作成後も開いたまま次の番号を提示する。元のTrack Groupと重なる使用済みPChannelは作成できない。空のPartのPChannelは、旧再構築版で定義した `qPCh` チャンクに保存する。開閉、鍵盤位置と選択中のPartはMacの表示設定に保存し、旧設定のTrack・Pitch・Controllerも読める。[Partの保存](../../modules/formats/src/segment_edit.cpp) · [表示設定](../../apps/desktop/src/Main.cpp)

## Releaseでの照合

1. `Parts Proof.pro` のSegment1でAdd Sequence Part(s)を開き、使用中の1は作成不可、Closeで文書が無変更であることを確認した。次に2と10を同じダイアログで作成した。新規Partは折りたたまれて表示され、ダイアログは3、11を順に提案した。
2. 第11小節（30,720 ticks）を表示し、PChannel 1と2を同時展開した。第2Partに音符を入力し、F11でPChannel 2を確認した。第1Partだけを折りたたみ、同じ位置に元の音符の細線が残った。PChannel 10を展開すると打楽器名が見え、入力した音符のPropertiesにPChannel 10が表示された。TimeSigのヘッダーはTrack Groups 1を表示し、ルーラーをドラッグするとルーラーだけが黒く反転した。
3. 保存後の独立RIFF検査で、追加した2つのSequence TrackにPChannel 2のMIDI 72を31,872 ticks、PChannel 10のMIDI 60を32,640 ticksで確認した。元のTimeSigとSequence、無関係のSegmentチャンク、別文書 `Mixed.sgp` はバイト一致した。
4. 別プロセスで第11小節、PChannel 1の折りたたみ、2と10の展開、および個別の鍵盤位置を復元した。保存カーソルから再生し、48 kHz Core Audio callbackの31,954 ticksで発音を確認した。音響録音・聴取は未実施。
5. `Mixed.sgp` では1本のSequenceをPChannel 1と3に分けて展開した。3のExpression表示、全選択で3の1音だけが選ばれること、折りたたみ・再展開後もその選択が残ることを確認した。

DebugとReleaseのCTestは各127件、core ASan／UBSanのCTestは126件成功した。範囲Overwriteが同じSequenceの別PChannelに及ばないこと、使用済み番号の拒否、空のPartの往復を回帰試験に追加した。合成入力、独立RIFF検査、表示設定、callbackとCTestのログは `local/evidence/gui03-sequence-parts/` にある。[回帰試験](../../tests/segment_edit_tests.cpp)

Partごとに表示するCCは現在1種類。CCの追加と複数レーンの同時表示、曲線とResetの操作、鍵盤試聴と縦ズーム、残るノート・Tempoの操作はGUI-03で継続する。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)

## 2026-12-09 最後のイベントを削除したPart

`Four bars for HALion.sgp` の1本のSequence TrackにはPChannel 1・2・10が同居する。旧Releaseの形式ライブラリでPChannel 10の4音を消すと、RIFF上のTrackは4本のままで、表示用のPart一覧は1・2に減った。PChannel 10は音符から推定されており、手動で追加したPartには `qPCh` でPChannelが記録されていた。[修正前後の再現記録](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/scratch/sequence-empty-part.bebYingl/reproduction.txt)

個別・範囲の削除と上書き貼り付けで最後のイベントがなくなったPChannelを、同じTrackに記録する。既存の `qPCh` の形式を引き継ぎ、複数の番号を保持する場合は追加分を `qPCs` に置く。修正版Releaseの画面でDeleteとカットの両方を試し、保存後にPChannel 1の4音と2の2音、全CCと他のTrackのバイト一致を確認した。別プロセスで空のPChannel 10を復元し、そこに入力したノートもPChannel 10に保存された。CTest 167件が成功した。[保存処理](../../modules/formats/src/segment_edit.cpp) · [回帰試験](../../tests/segment_edit_tests.cpp) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/scratch/sequence-empty-part.bebYingl/ctest.log)
