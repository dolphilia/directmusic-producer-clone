# 条件付きDLSのTransport再生とWAV書き出し

2026-11-12（日本時間）。DLS DesignerとSequence鍵盤で使っていた `cdl ` の評価を、通常のTransportと範囲WAVにも接続した。Transport、Secondary、Transition、Style／Motif、SegmentRefとScriptの起動はCore Audioの出力レートで判定する。範囲WAVでは指定した書き出しレートを使い、内部で起動するSegmentにも引き継ぐ。DLS DesignerとSequence鍵盤の試聴には引き続き `DLS Conditions (Audition)` のプロファイルを使う。[原版のDLS画面](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md) · [MIDI AssociationのDLS Level 2](https://midi.org/dls-level-2) · [Windows SDKのCDL照会](https://raw.githubusercontent.com/microsoft/win32metadata/main/generation/WinSDK/RecompiledIdlHeaders/shared/dls2.h)

Macの内蔵音源は、DLS Level 1／2の完全対応とGM／GS／XGハードウェアへの照会に偽を返す。条件が偽か解決不能のCollectionまたはRegionは発音から外す。割り当てたDLSが全て外れてもPChannelの音源割当を保ち、合成音には切り替えない。Articulationの条件は適用可否に反映し、解決不能な条件は画面に通知する。元の式、PCM、Bandの参照は保持する。実機能を反映した照会値と解決不能時の動作はMacの仕様（I）。[試聴の設定と受入](reconstruction-gui-dls-conditions-2026-11-12.md)

## 配布ZIPから展開したアプリでの結果

固定JUCEからarm64 Releaseを新規構成し、ZIPを展開したアプリで検証した。MacBook Pro（Apple M1 Pro、macOS 15.6.1）の内蔵出力は48 kHz／256 frames。合成Projectの同じ鍵60に、出力48 kHzに合う330 Hz、それ以外のレートに合う550 Hz、未知の照会を持つ770 HzのRegionを割り当てた。試聴プロファイルは全操作で `44.1 kHz QA` のままにした。[合成DLSの生成コード](../../local/evidence/gui05c-conditions/fixture.cpp) · [更新したZIP](../../build/r7-dls-distribution/DirectMusic%20Producer%20macOS%20arm64.zip) · [候補のSHA-256](../../local/evidence/r7-dls-transport/candidate.sha256)

| 操作 | PCMの結果 |
| --- | --- |
| Play From Startと演奏WAV収録 | 330 Hz。2.000秒で自然停止 |
| 同じ設定でDLS DesignerのAudition | 550 Hz。画面は1適合、1条件偽、1解決不能と表示 |
| 別プロセスで48 kHzの範囲WAV | 330 Hz。演奏開始位置を揃えると通常再生の収録と96,000 frames全て一致 |
| 別プロセスで44.1 kHzの範囲WAV | 550 Hz。88,200 frames |

変更前の候補の48 kHz書き出しでは、330／550／770 Hzの3成分が同時に出ていた。更新後は各条件で対応する成分だけが検出され、4入力ファイルのSHA-256は一致した。以前の条件付きS3を再生成すると、DLSは330 Hzになり、Wave配置の4,800 framesは基準と一致した。S4の埋め込みStyle、S5・S6、AudioPathのRight割り当てのWAVは全バイト一致した。[独立照合](../../local/evidence/r7-dls-transport/verified.json) · [入力のSHA-256](../../local/evidence/r7-dls-transport/input.sha256) · [Core Audio診断](../../local/evidence/r7-dls-transport/live.json)

Debug／ReleaseのCTestは各144件、core ASan／UBSanは143件成功。追加の試験では、直接再生、SegmentRefとScript経由のWAV、偽のCollectionが無音を保持すること、元のDLSのバイトを検査した。音響録音・聴取と物理MIDIは引き続き未検証。[Release CTest](../../local/evidence/r7-dls-transport/ctest-release.log) · [core ASan／UBSan](../../local/evidence/r7-dls-transport/ctest-asan.log)
