# Segment内蔵Patternの編集・保存・再演奏

2026-11-12（日本時間）。GUI-05Eの内蔵PatternをmacOS arm64のReleaseで照合した。SDKの `RIFF DMPT` と、FarmGameのSSBirdに記録された単一Pattern・Part・PartRefの構造を参照した。Macでは、同じ構造を持つ合成のImported Patternと、TimeSig・Bandだけを持つAuthorを用意した。[Pattern／Style Trackの調査](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [DirectX SDKのPattern Track Form](https://documentation.help/DirectMusic/patterntrackform.htm) · [合成入力の生成](../../local/evidence/gui05e-pattern/fixture.cpp)

| Releaseの操作 | 確認結果 |
| --- | --- |
| AuthorのAdd New TracksでPattern Trackを選ぶ | Cancelでは追加されず、OK後にTimelineへ `1: Pattern` が出た。TimelineのダブルクリックでPatternの子エディターを開いた |
| ピアノロールとPattern／Partの編集 | Grid 1にC4を置き、Note Propertiesで音高を64へ変更した。名前欄に入力してEscで元のPatternへ戻し、続けてEmbedded Phraseを確定した。Part参照はPart 1 |
| Track Group AssignmentとFlags | Track Groupsを1から1・3へ変更し、Undo／Redoで双方の値を確認した。Enable Playをオフにした演奏はCore Audio callbackの非ゼロ0 frames。オンに戻して同じSegmentを演奏した |
| 別起動でAuthorを開く | `Grid Start 1`、長さ192 ticks、音高64を復元した。親Segmentからの再演奏は4.000秒で自然終了し、初回と別起動のDLS／非ゼロは各12,000 frames |
| TreeからImported Phraseを開く | 既存のDMPTをピアノロールで開き、無変更保存した。Imported Pattern、Separate Style、DLSのSHA-256は操作前後で一致した |

Author.sgpを独立に読み、`DMTK > DMPT > pttn > part` に音符1件と対応するPart GUID参照を確認した。Track Groupのマスクは5、Flagsは既定の0x38。既存のTimeSig・Band Trackは入力と同一のバイト列だった。別起動後にアプリの範囲書き出しで作った48 kHzのWAVは192,000 frames。第1小節の左側はframe 6,000から6,000 frames、第2小節の右側はframe 102,000から6,000 frames発音し、それ以外は0だった。各発音の値は左836、右−1,670。Segment所有の2つのBandが反復した同じ音符の音源と定位を切り替えた。[再起動画面](../../local/evidence/gui05e-pattern/02-restored.png) · [範囲WAV](../../local/evidence/gui05e-pattern/output/Embedded.wav) · [独立検査](../../local/evidence/gui05e-pattern/verify.py) · [検査結果](../../local/evidence/gui05e-pattern/verified.json)

MacではTimelineとTreeから共通のPattern子エディターへ入り、編集の履歴を親Segmentに置く。演奏計画を作るときにPatternの小節長で反復を展開し、Segmentのテンポと時刻ごとのBandを適用する。Variationは同じ演奏内で順に進む。Reset Variation Orderをオフにしたときの再生間の履歴引継ぎと、Send Notificationsの通知配送は保存値に対応する後続の検証に残る。今回の演奏はCore Audio callbackと範囲書き出しで確認し、音響録音・聴取はR0-04で扱う。

Debug／ReleaseのCTestは各138件、core ASan／UBSanは137件が成功した。新しい回帰試験ではDMPT内の未知chunkとpadding、Undo／Redoのバイト一致、2種類のVariation、Bandの切替時刻、Enable Playを検査する。次は外部Styleの参照、Seed、Band／Tempoの取込みとCompose ChordsをS4へつなぐ。[回帰試験](../../tests/segment_ref_tests.cpp) · [S4の受入](../plans/original-gui-fidelity-plan.md#styleと和声の受入手順)
