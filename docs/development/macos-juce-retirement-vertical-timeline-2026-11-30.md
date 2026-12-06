# 縦Timelineのピアノロール・ルーラー・時刻イベント列

2026-11-30、macOS arm64 Release。先行候補は実行ファイルSHA-256 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作はいずれも独立した場所へ展開し、固定Reskiaと署名を確認した。各ReleaseのCTest 160件、時刻イベント移行後の比較構成159件が成功した。[先行候補の識別と実行環境](macos-juce-retirement-baseline-2026-11-30.md)

| 範囲 | 実行ファイルSHA-256 | ZIP SHA-256 |
|---|---|---|
| ピアノロールと鍵盤 | `125c08cd47ffe885f041ad29568bcfd78364d2c2444417f6d894b6ec02792fad` | `706ef0f9958d228a83c581c63a0396ea6d1db320a9bd15a80d7be69a8eebadb8` |
| ルーラーと範囲 | `7b58476c76e9f940a6356414806453a328bbd7801c15b8d637978a3a35828884` | `1d526e1fee96fc46de5ea631787e52a89d0fbcbd319e439a4b98c2ed1f903e6f` |
| CCと時刻イベントの列本体 | `9eee054af0cb4972f566b720c9e94e3682f5b720047e0989212d9117baffe8b2` | `889915ce423884da42d68ea3e37fe197f88af03b302d68be3f3e5d0ab93dbd8c` |

素材は `Vertical Integration.pro` (`44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b`)、 `00 Integrated Segment.sgp` (`53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015`)、 `01 Integrated Child.sgp` (`86dc30e88b400002c3b570ff230c9b7d858f337810a2223fc09caa46b830aab2`)、 `Click.wvp` (`ead22d7e67892132cb0468ff9213bf90ad847c4d100bf4fc3fa37f0a819242a5`)。UI設定 `81e0b989f5d89242119ed6edd834add6d1c5179e2e20381b60d2f7cbdb010ebe`。各試行は別作業コピーを英語1280 pt・2×で開いた。共通設定は `PRODUCER_APPKIT_WINDOWS`、 `PRODUCER_RESKIA_CONTROLS`、 `PRODUCER_RESKIA_EDITORS`、 `PRODUCER_APPKIT_RESKIA_FRAME` を各1。初回は `PRODUCER_NATIVE_VERTICAL_PIANO=1`、ルーラー以降は `PRODUCER_NATIVE_VERTICAL_TIMELINE=1`、時刻イベントの試作では `PRODUCER_NATIVE_VERTICAL_EVENTS=1` も使用した。[先行試験の素材と操作](macos-reskia-timeline-vertical-2026-11-29.md)

## 操作と保存

StandardのVerticalから通常操作で開いた。第1列のノートを右上へドラッグし、Escで取消して保存したSGPは入力と全バイト一致した。同じドラッグを解放して確定するとC4・0 tickがD4・768 tickになり、長さ1,536 tickは保持した。横に切り替えてUndo／Redoを行い、縦に戻して保存。両候補のSGPは `4746df555bcefcbb0ca65acd81504bd93ef7a59450e408c0aa824ce82b913cae`。別起動で縦レイアウトを再読込し、編集したノートと表示を確認した。

ルーラーをドラッグし、開始カーソル192 tick、選択範囲、拍と境界を照合した。ヘッダーからMusic→Clock→Musicを往復した。ツールバーの拡大・縮小ではカーソル1,058 tickを保持し、61→76.25→61 pt／四分音符、表示開始0→212→0 tickが一致した。

時刻イベント候補ではExpression曲線を上へ61 ptドラッグした。Escでは入力を保持し、確定で開始2,304→3,072 tick、長さ2,304 tick、値104→80を保持した。Segment Triggerも上へ61 ptドラッグし、EscでCC編集直後のバイト列を保持した。確定後の論理は3,072→3,840 tick、物理は3,095→3,863 tickで、参照は `01 Integrated Child`。横のUndo／Redo、縦の別起動を照合した。CCのみのSGPは `f54b45f6fdff9f71b99e2eba9b602c9d6bd43446dfcf38ac967f6e73baf678e0`、両項目の確定後は `44671aad43d76265ccac525a2cdc36368f96123219cb0f527738b0d439212448`。

## 描画、計時、書き出し

座標・入力と履歴は既存の縦Timelineを共有し、専用NSViewがReskiaとSkParagraphで本文を描く。専用面のピアノロール、鍵盤、ルーラー、対応する時刻イベント列と位置線は、既存のGraphicsのクリップから外す。列見出し、スクロールバー、メニューと別の専用列は既存ホストの経路を使う。

ルーラー試作の初期画像でピアノロール618,856画素、ルーラー罫線424画素、ループ線周辺4,308画素が一致した。鍵盤の39,064画素中287の差は文字領域にあった。ルーラーは127,624画素中、Music表示で221、Clock表示で1,179に差があった。時刻イベント試作の確定後、Expressionは250,432画素中96に差があり最大8。Triggerは216,720画素中994に差があり最大255。選択前後の輪郭・文字と、実際のクリック領域・保存を別々に確認した。

別プロセスに保存済みのUI設定とProjectを渡した。操作前から縦表示になったログとAXを確認してから診断画像を照合した。時刻イベント候補の専用PNGは `dff6adaf44b259b77ab6c95ce5cbdd7b242a4f2e6b1a78ea1aa12ba2d672ee7e`、全窓PNGは `15ba6aaf90bc1a6d7fcdfad35b965922617b253a03608f3d587665c7a10bb97d`。ルーラー候補の専用PNGは `8f3c1e6a21e94c3670b4b17805cfdfcf52384dc260eb0e9a57cf64b9da711598`。起動タイマーが縦への切替前に水平表示を採取した試行は、縦表示の証拠から除いた。

CCとTriggerの操作ログでは先行のCanvas描画27回のp95は10.348 ms。試作の縦専用ビュー20回の描画p95は3.437 ms、提示1.276 ms。先行は既存Canvas全体、試作はそのうち専用ビューが担当する範囲。リサイズと選択で広い再描画も残り、入力から可視更新までのp95、実機再生中のコールバック欠落と同時の負荷は引き継ぐ。

0〜6,144 tickのWAVは48 kHz・16-bitステレオ各192,000フレーム。両候補で入力 `22c0d342b2be333a832ddf754e29a1789d356272365cf4dced3ed71b8669bca5`、ノート編集後 `cafde9a1e0835198b89842cab957a19323ca96b76d923b62515365609d9c0b0b`、CCとTrigger編集後 `0e0464adf59fff3154f573ef96f6171895f81b880a25ca955b4ed7b3d9af53c3`。各ペアは全バイト一致した。GUIとWAVを比較したときは応答しないCore Audioのデバイス情報を診断用ライブラリで切り離した。通常起動での鍵盤試聴、Keyboard Follow・Page Turnの演奏中追従、Clock Timeループ、日英・狭幅・1×・倍率往復を再試験する。[音声デバイスの診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/` 以下の `vertical-piano-tests/`、 `vertical-ruler-tests/`、 `vertical-event-tests/`。各独立コピーの `edit` と `reopened` に操作画像・AX・ログ・保存SGP、 `restored-native-final` に設定と診断画像、 `pixels.json` と `vertical/wav.json` に比較結果がある。位置と音符の保存は `scratch/vertical-segment/VSEG-01/read-notes`、CCとTriggerは `VSEG-07/read-controls` と `VSEG-06/references` で読み戻した。
