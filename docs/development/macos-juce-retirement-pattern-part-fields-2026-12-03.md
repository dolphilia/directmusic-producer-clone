# 内蔵Pattern TrackのPartタブ

PChannelと反転範囲の入力をAppKitに移し、数値欄の枠、スピンとラベルをReskiaで描く。Automatic Inversionで範囲欄が無効になる動作、音名の解釈、確定時の範囲補正、受け渡す編集コマンドは既存の処理を使う。続いてPart NameとPChannel NameをAppKitに移し、Part Name、PChannel、PChannel Nameの順にTabで移動できるようにした。PChannelの改名が使えないとき、名前欄は読取り専用になる。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 対象 | 展開したarm64実行ファイルのSHA-256 | ZIPのSHA-256 |
| --- | --- | --- |
| 数値欄 | `8104c50b8bb4093dad6508640d5d70c48c1560777eb17370600648fe2bb96ab3` | `a9e7cb65f5b7203eb97733cf0fe6962bcd47018ffca57896c494417a5960b297` |
| 名前欄 | `6f828a2b9ba83a5ab5f6b23d66e638a8f684a4adeda4697204a801e488da9d4e` | `8d5dbb1a6e88fd5ce9b56eee73ff7a6385f089cb9b412e07d036a5dbc0670128` |

両候補で標準160件と比較159件のCTestが通過した。両方とも展開アプリの署名を検証し、保管先で候補253ファイルずつと、数値欄231件・名前欄185件の操作資料を照合した。[数値欄の保管台帳](../../local/external-storage/juce-retirement-pattern-part-numbers-2026-12-03.tsv) · [名前欄の保管台帳](../../local/external-storage/juce-retirement-pattern-part-names-2026-12-03.tsv)

- `Project2.pro` の `Segment1.sgp` を個別に複製し、英語2×、日本語1×、比較の英語2×で操作した。PChannelで12の下書きをEscで取り消し、7を入力して上のスピンで8にした。Automatic Inversionをオンにすると範囲を変更できなくなった。オフに戻してC7とC2を入力し、低音欄への無効値3を取り消す動作を確認してから、スピンでC♯2に変更した。Undo／Redo・保存後の別起動で値を復元した。RIFFの差は `prth` の範囲25／84、`pptd` のAutomaticフラグ、`prfc` のゼロ起点PChannel 7だった。保存SGPのSHA-256は3件とも `89179f64f8413821f442f29e97516ca8a3e74aa47223f2404e4026c182bb75ea`。
- 名前欄は両言語でEscの取消しを確認してから `Arrangement part` と `Lead channel` を確定し、Projectの保存と別起動で復元した。数値欄まで移行した比較候補では2回目のTabでPChannelに留まり、クリックでPChannel Nameへ移れた。保存SGPのSHA-256は3件とも `b6f7e4e82f5783cd28fd8e8394cc33b9328ac545a88ab1ffb0f01777da05d8c0`。入力との差はPartRefの `pprc` と名前の `UNFO/UNAM`、Projectの `pjpn` と参照先 `filh` の時刻・サイズだった。候補間でProjectの差は `filh` の時刻に限られた。
- 日本語1×では候補ごとに初回サーフェス作成の失敗を注入し、その後の入力と別起動を照合した。名前欄では日英とも同じASCII名を使用した。日本語IME、診断PNGとCore Audioは隣接するPatternタブの受入記録を参照。[Patternタブの受入](macos-juce-retirement-pattern-track-body-2026-12-03.md)
