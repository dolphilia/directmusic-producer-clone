# Marker・Tempo・Time SignatureのProperties

共用Propertiesの行を使うMarker、TempoとTime Signatureの時刻・数値欄をAppKitへ接続した。桁数、スピン、確定条件と既存の履歴を引き継ぐ。MarkerのTypeは読取り専用で、アクセシビリティに値も渡す。続いてTime Signatureの見出し、拍子ボタンと音符・分割記号をReskiaで描き、既存の拍子ダイアログと閉鎖後のフォーカスをつないだ。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 対象 | 署名・展開したarm64実行ファイルのSHA-256 | ZIPのSHA-256 |
| --- | --- | --- |
| 時刻・数値欄 | `8dd5c720b1be0569bc455e019024fc03e6a8466ce26d9e090f9d505cc48a9957` | `8fba83a0c268a20b821cbfb3bb7205eb813e98fcc0b4538607b450b057d6d82f` |
| 拍子ボタンと見出し | `71694a54172f1070535906bb0c230ec4f7e5242b22ce3bc73f905ce3ab53ae37` | `7e3f7a86745fe8d79b3f83569aef816673e6a51a9a332f87363da833c4df7876` |

両候補で標準160件と比較159件のCTestが通過した。保管先で候補と操作資料のハッシュ、両展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-property-timing-2026-12-03.tsv)

- `Event Track Study.pro` で上段のMarkerと下段のEnter Switch Pointを選び、英語2×と日本語1×で種類とGrid 3を確認した。上段の入力をEscで取り消し、Returnと下向きスピンの両方でGrid 2を確定した。Undo／Redo、保存・別起動と英語2×の診断PNGを確認した。保存SGPは先行と一致し、SHA-256は `496fbb28b26f07b7f05bfc36a17e0f20c30af585cfb4e430c20bf30799bd1f49`。独立検査では `play` が4,224→4,032 tickに変わり、下段の `vals` は4,224 tickを維持した。
- `Tempo Study.pro` の `Tempo Boundary.sgp` で96.50 BPMへの取消しと、Tabで111.75 BPMを確定する操作を日英で照合した。履歴と別起動を含め先行一致のSGPとなり、SHA-256は `6c06c04103c37abc273cb750dfda709a8fcc0af63a944c2f14e23598fb17bd0f`。`tetr` の4,608 tickのBPMだけが変わった。保存したProjectを新しいプロセスで開き、48 kHzのCore Audioで初回12,940非ゼロフレーム、再演奏を含む計36,120非ゼロフレーム、両Stop後のピーク0を確認した。
- 同じTempo素材を別コピーから開き、6/8・3分割の拍子ボタン、ダイアログのEscと親ボタンへのフォーカス復帰、空小節でボタンが無効になることを日英で照合した。Measureを4から3へ変更し、履歴と別起動を確認した。日本語1×でボタン面の初回失敗後に復旧し、英語2×では診断PNGを採取した。保存SGPのSHA-256は両候補と先行で `856a6b8b817349b0833c08b66cfa2fb07746fdf9c03f9c3e56cebd9df131eaf1`。`tims` の6/8が9,216→6,144 tickへ移り、`segh` の長さは48,384→47,616 tickになった。

0〜11,520 tickの範囲WAVは各試行で先行と全バイト一致した。いずれも48 kHz・ステレオ16-bit。Markerは360,000フレームで `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`、Tempoは360,692フレームで `d138edf466099d669e61b6ef36676763de920a49326af8c2536361921c132272`、Time Signatureは362,283フレームで `44ea9eea14a9e8030cffc657b516722e35d77d6592e15156f3620f97bfa0fb2f`。
