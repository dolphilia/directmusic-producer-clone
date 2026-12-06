# Signpost TrackとMarker TrackのAppKit本文

2026-12-05。段階4・6b。Signpost TrackはTrack Group Assignment、Flags、Audition Settingsの3タブ、Marker TrackはTrack Group Assignment、Flagsの2タブを共用のAppKit窓へ直接配置した。どちらも埋め込みpeerを使わない。Track編集と保存は共用するC++の文書処理を使う。Signpost Trackは他の本文から戻ったときに直前のタブを復元する。[AppKit本文](../../apps/desktop/src/editors/NativeTimedTrackProperties_mac.mm) · [Track設定の読込みと変更](../../apps/desktop/src/editors/ProducerProperties.cpp)

受入候補の展開済みarm64実行ファイルは `be41d4d2a247adb01660e81afa8c54891cc1e3bebc2cc587641c586011f5bce1`、ZIPは `9e27cb848d0b4db0896748bf4882becf680e4b00ca18be9ae8cbfe323430aa27`。標準ReleaseのCTest全160件、比較構成全159件が通過した。再リンクと展開済み候補の `__TEXT,__text` は一致し、専用描画104オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-native-event-tracks-signed.vd4pvM/)

## Signpost Track

`S4 Integration.pro` の `Embedded.sgp` でイベントのGroup F→EとCadenceの解除に続けて、Track Group 1→2、Activity Bypass→Medium Highを編集した。英語1280 pt・2×と日本語900 pt・1×で、候補の取消し、初回の描画失敗からの復旧、保存・Undo／Redo・別起動を照合した。いったんSignpostイベントのPropertiesへ切り替え、Trackへ戻るとAudition Settingsに復帰した。4編集後の保存SGPは先行と全バイト一致し、SHA-256は `08b1d2119fc08368f85f6ab4d581757fb785c1158756342ee863720f5847f8b2`。[英語・診断PNG](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/signed-signpost-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/signed-signpost-ja1/) · [独立RIFF照合](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/signpost-choices-report-en2.json)

Track Groupの一覧は51×90 pt、Activityの一覧は99×57 ptで、先行と全行のクリック領域が一致した。英語2×では一覧の18,360画素と22,572画素がそれぞれ全画素一致した。複数グループ `0x5`、未知Activity `99` の入力を開き、無効なActivity表示の保持、ホイールでのGroup 32選択、Undoと再起動を照合した。Group 32の保存SGPは先行と全バイト一致し、SHA-256は `bf19ea291e95c4286381f175ac34d6fb97cdc1f536dccdc9f702947e6e6b3339`。[候補の画素・操作領域](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/signpost-choices-report-en2.json) · [複数グループと未知Activity](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/signed-signpost-unusual/)

FlagsではRecompose on Playの変更・Undo／Redo・別起動と、Enable Controlの無効状態を照合した。フラグ変更の保存SGPは先行と全バイト一致し、SHA-256は `9197bbb06d6c2b636beefa4209bce0ca9b8883b48ff075d6059dd3569d60d41e`。GroupとActivityを編集したProjectの範囲WAVも先行と全バイト一致した。同じProjectの48 kHz Core AudioはDLS 384,000フレームで自然終了し、経路欠落、外部コールバック欠落と締切超過は0件だった。[Flagsの保存と別起動](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/flags-signed-en2/) · [Signpostの範囲WAVと再演奏](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signpost/signpost-audio/report.json)

## Marker Track

`Event Track Study.pro` の `Segment1.sgp` でMarker Trackの見出しを選んだ。日英でGroup 2を追加し、Enable Controlを解除した。Enable Playの無効状態とSend Notificationsの有効状態、2回のUndo／Redo、別起動を照合した。独立RIFF検査で `trkh` のグループが1→3、`trkx` のフラグが8→0となり、変更前後のその他のチャンクは一致した。保存SGPは先行と全バイト一致し、SHA-256は `92d0287e77cb07a89bfaaed8118ee941d8b1048daef2552f45b499df01de9465`。48 kHz、192,000フレームの範囲WAVは先行と全バイト一致し、別起動のCore Audioで初回21,504 DLSフレーム、停止・再演奏、両停止後のピーク0を確認した。[英語と診断PNG](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signed-marker-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/signed-marker-ja1/) · [RIFF、PCMとCore Audio](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/marker-audio/report.json)

共用するScript TrackとSegment Trigger Trackでは、編集可能範囲、Group 32、再生・設計フラグ、履歴・別起動を再試験し、受入済みの保存SGPと全バイト一致した。[共用部品の再試験](../../local/juce-retirement-dec01/appkit-native-event-track-proof.5x0Tvr/timed/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-event-tracks-2026-12-05.tsv)
