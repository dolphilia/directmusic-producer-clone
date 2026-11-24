# Band0の打楽器鍵盤・切替時刻・外部DLSの照合

2026-11-12（日本時間）。GUI-05BをmacOS arm64のReleaseで照合した。埋め込みBand0の入口とOrgan 1／Roomの保存は[GUI-05Aの記録](reconstruction-gui-band-editor-2026-11-12.md)にある。今回の打楽器鍵盤はSEG-09の原版撮影を比較元とし、時刻とPCMは出自が明確な合成入力で測った。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [原版のRoom鍵盤](../../legacy/windows/docs/analysis/original-gui/figures/timed-98-room-in-parent.jpg)

## Roomの鍵盤

Band Studyを別起動し、第2小節頭でPChannel 10を展開した。楽器欄に `Room`、その直下の鍵盤に `Hi Agogo`、`Low Timbale`、`Low Bongo`、`Hi Bongo` などの打楽器名を確認した。Mac側は楽器欄に16 ptを取り、名前と対応するロールの行を揃えた。鍵盤の種類は現在位置で有効なpatchの打楽器ビットに従う。未割当時は従来どおり16チャンネルごとの10番を打楽器表示にする。比較画像は論理1280×800 ptで、Retina 2倍の実機画面からアプリ内の比較用機能で1倍に採取した。Roomの名称照合には前回のBand Studyを使い、撮影時はPChannel 10だけを展開した。[Mac ReleaseのRoom画面](../../local/evidence/gui05b-playback/03-room-keyboard.png)

## 外部DLSと発音境界

合成Project `Playback Study.pro` は `Boundary.sgp` と `Owner.stp` を参照する。SegmentのBand TrackとStyle内にそれぞれ `DMBD` があり、楽器の `DMRF` は所有文書からの相対パス `media\Signals.dls` とDLSのGUIDを持つ。ProjectにはDLSを登録せず、別起動時もファイル参照から解決した。同じDLSの別patchに再割当するときに有効なファイル名を保持するよう修正した。別のDLSへ割り当てると旧ファイル名は無効になる。SegmentのBand TrackとStyleのBandの位置、および楽器単位の外部DLS参照はSDK形式を参照した。[DirectX SDKのBand Track Form](https://documentation.help/DirectMusic/bandtrackform.htm) · [Style Form](https://documentation.help/DirectMusic/styleform.htm) · [Band Form](https://documentation.help/DirectMusic/bandform.htm) · [合成Projectの生成コード](../../local/evidence/gui05b-playback/fixture.cpp)

SegmentのBand0をPartの楽器欄から開き、PChannel 1のVolumeを92から80に変えて保存した。別起動で `Pan R29`／`Vol 80` が戻り、外部DLSで先頭から再演奏した。保存前後のSGPはVolumeの1バイトだけが異なり、論理2304・実2303、PChannel 0・1・9、相対パスとGUIDを保持した。DLSファイルのSHA-256は前後とも `749a7ace70ef625c2a0847b8839be07c18c852590223bc63d81e930754c51c40` だった。[保存とPCMの独立照合](../../local/evidence/gui05b-playback/verify.py) · [照合結果](../../local/evidence/gui05b-playback/verified.json)

48 kHz・4/4・120 BPMで、1音につき16 framesの定値PCMを使った。前後のWAVの各96,000 framesを音符時刻とPan／Volumeから独立計算し、左右ともint16誤差0だった。先行Bandの正値からBand0の負値へ切り替わったのは論理時刻の1 tick前、実時刻2303だった。Band0のVolumeを80に下げた後も開始フレームと左右の配分は変わらず、PChannel 10のPCMも同じだった。[編集前WAV](../../local/evidence/gui05b-playback/boundary-before.wav) · [別起動後WAV](../../local/evidence/gui05b-playback/boundary-after.wav)

| Tick | 開始frame | PChannel | 編集前のL／R | 別起動後のL／R |
| ---: | ---: | ---: | ---: | ---: |
| 2302 | 71938 | 1 | 587／595 | 587／595 |
| 2303 | 71969 | 1 | −672／−1454 | −584／−1264 |
| 2304 | 72000 | 1 | −672／−1454 | −584／−1264 |
| 2500 | 78125 | 10 | 392／396 | 392／396 |

## Styleの所有と試聴

`Owner.stp` のStyle Bands一覧から `Style Pan` 子窓を開き、Panを0から127へ変更した。子窓を閉じるとStyleへ戻り、`Audition Style` PatternをDefault Bandで試聴した。保存後のSTPで変更されたのはBandのPanの1バイト。別起動後の子窓で `Pan R64`／`Vol 127` を確認し、Patternを再試聴した。Releaseの試聴経路を使う独立実行では、外部DLSの定値PCMが左のみ約0.067398から右のみ約0.067398に移った。[Style試聴の計測コード](../../local/evidence/gui05b-playback/styleprobe.cpp) · [左右の計測結果](../../local/evidence/gui05b-playback/style-audition.csv)

別起動後のCore Audio callbackはSegmentの64 DLS framesとStyle試聴の48,480 DLS framesを出力し、エラー欄は空だった。Debug／ReleaseのCTest各137件、core ASan／UBSanの136件が成功した。試聴の左右レベルはオフライン、発音はcallbackの計測で確認した。WindowsのGM音源との音色比較と音響録音・聴取は未実施。次はGUI-05Cで空のCollectionからDLS／Waveの作成・割当・保存をつなぎ、S3を照合する。[Core Audio計測](../../local/evidence/gui05b-playback/after-replay.json) · [DLS回帰試験](../../tests/dls_edit_tests.cpp) · [残る受入条件](../plans/original-gui-fidelity-plan.md#専用エディターと統合の比較順)
