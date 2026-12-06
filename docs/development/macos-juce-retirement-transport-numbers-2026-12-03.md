# MetronomeとAlternate TempoのAppKit数値入力

MetronomeのVelocity・PChannel・Count-In BarsとAlternate Tempoの倍率をAppKitで入力し、枠をReskiaで描く。上下スピンのクリック・押し続けとAXは既存の部品を使い、数値編集中のReturn／Escは各フォームの確定／取消しへつなぐ。[Transport設定](../../apps/desktop/src/appearance/TransportOptions.cpp)

先行は `40aa46ff…` の数値欄。署名展開候補の実行ファイルは `4a848de9927c4d805de2e02983428f4eb90f3f91cf0b4b6e5712b0c2af35c4b0`、ZIPは `e72c5e2b585d9fa1cabd83cde02f36217748f7ef53bf411af7a6ed16bd183dc3`。標準160件、比較159件のCTestが通過した。保管先で候補253ファイルと試験資料118ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-transport-numbers-2026-12-03.tsv)

- 英語2×と日本語1×でBeat One Velocityへ101と入力し、上スピンで102、TabでBeat One Note valueへ移動した。PChannelを7にし、Returnで確定した。Count-In Barsの2への変更をEscで取り消し、別起動で102、7、0を確認した。日英と先行のMetronome設定の全属性が一致した。
- Alternate Tempoは124.5%を入力し、下・上スピンで123.5%・124.5%、Returnで確定した。119%への変更をEscで取り消し、同じ起動と別起動で124.5%を確認した。日本語1×の両フォームで初回サーフェス作成失敗から復旧し、試験後に2×へ戻した。
