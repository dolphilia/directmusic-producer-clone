# S4 Style・和声・Motifの統合受入

2026-11-12（日本時間）。macOS arm64のRelease版で、共有Partを持つStyle、Chordmap1、DLS、内蔵Patternと外部Styleを使う2本のSegmentを1件のProjectに揃えた。合成入力は4/4・120 BPM。Groove 80で選ぶPatternと、和声に応じた音高を左のDLS音で識別し、Motifの所有Bandを右に定位させた。[S4の手順](../plans/original-gui-fidelity-plan.md#s4を同じprojectで通す) · [合成入力](../../local/evidence/s4-integration/fixture.cpp)

| Releaseでの操作 | 保存と演奏の確認 |
| --- | --- |
| Style DesignerのPattern一覧からLiftを開き、最初の音符を伸ばしてTreeからBaseへ切り替えた | 共有中はBaseにも長さ384 ticksが反映された。LiftでMake Part Uniqueを実行し、第4拍の音符にVariation 2を加え、Groove範囲を70〜100に設定した。保存後、Baseは元のPart GUIDとGroove 0〜69、第4拍のVariation 1を保持し、Liftは新しいGUIDと所属マスク `0x3` を持つ |
| TreeからaccordionのPropertiesを開き、Start・Loop・Boundaryを編集した | 開始192 ticks、ループ384〜1536 ticks、反復6回を保存した。Barlineへ切り替えてからBeatへ戻した。別起動で3タブに設定が戻り、`mtfs` の境界値は4096。Motifの音符、StyleとMotifのBandは作業前と一致した |
| EmbeddedのTreeから内蔵Patternを開き、最初の音符を伸ばした。EmbeddedとExternalのTimelineでCompose Chordsを実行した | 内蔵Patternの長さ576 ticksは親Segmentの `DMPT` に保存された。両SegmentにC→F→Gが0／2304／3072 ticksで入り、ChordMapのGUIDも一致した。ExternalのStyle参照と固定Seed 321、各SegmentのBandを照合した |
| ExternalをテンプレートにStylePlayerで12小節を生成した | Chordmap1・Rising・Variation 2・Seed 321を使用した。Groove 80でLiftの第4拍の音符だけが選ばれ、1小節目はMIDI 65、以降は67。別プロセスで設定を読み戻してRecomposeし、Projectと参照先を含む7ファイルのバイト列が一致した |

両Segmentの保存済み作業コピーをReleaseの範囲書き出しで最初の4秒ずつ確認した。Embeddedは先頭音の18,000 framesが繰り返される。Externalは1小節目の先頭で12,000 frames発音し、2小節目はVariationが切り替わって第4拍だけが鳴る。両方で第1小節第4拍のFと第2小節のGを左chのPCMで識別した。[内蔵PatternのWAV](../../local/evidence/s4-integration/output/Embedded.wav) · [外部StyleのWAV](../../local/evidence/s4-integration/output/External.wav)

生成したArrangementをPrimaryにし、MotifエディターのSaved Boundaryでaccordionを重ねた。初回・別起動とも演奏開始から48,000 framesのBeatで右chが始まり、開始位置とループに対応する10音を確認した。両回でMotifを個別停止し、別起動の収録では10音目が3,000 framesの途中で終了した。左chはその後も続き、両プロセスでPrimaryが24.000秒で自然終了した。初回の収録は演奏終了前に確定したため、演奏開始に揃えた先頭20秒の左chを比較し、960,000 framesが一致した。[初回の収録](../../local/evidence/s4-integration/output/Layered-1.wav) · [別起動の収録](../../local/evidence/s4-integration/output/Layered-2.wav) · [独立読取](../../local/evidence/s4-integration/verify.py) · [照合結果](../../local/evidence/s4-integration/verified.json)

ReleaseのCTestは141件成功。S4はCore Audioへ送るミックスと保存データで受け入れ、音響録音・聴取はR0-04に残る。原版資料は画面と観測済みの操作の基準に用いた。StylePlayerのSeed欄は検証画面で下端のボタンと一部重なった。値の入力・復元は確認済みで、狭い作業領域での表示はGUI-07で再確認する。[原版のStyleとMotif](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md) · [次の4トラックの受入手順](../plans/original-gui-fidelity-plan.md#gui-06aの受入手順)
