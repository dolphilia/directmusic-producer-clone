# 固定版のVoiceOverと長い行メニュー

macOS 15.8.3（24H241、arm64）のログインセッションで、`libcocoa` の `6f229f1` を含む固定版を確認した。VoiceOverの音声言語は日本語で、試験画面の表示は英語、倍率は2×。画面の読み上げ文言はVoiceOver字幕から照合し、フォーカスと操作結果は別プロセスのAXクライアントで確認した。試験後はVoiceOverを開始前のオフに戻した。 [固定版の構成](../../cmake/ProducerLocalLibraries.cmake) · [先行する固定版のビルド](desktop-libcocoa-refresh-2026-12-08.md)

## 独立デモ

ControlとOptionを別々に押下し、操作キーを送ってから各修飾キーを解放した。この入力で、ネイティブツリー接続の `Demo Project` に `VO+Shift+M` を送り、親メニューを開いた。VoiceOverの上下キーで `Delete unavailable` に移動すると、字幕に項目名と「淡色表示」が出た。`VO+Space` で実行を試みてもメニューは開いたままで、`Include details` のチェックは保たれた。

続けて `Sort options` に移動して `VO+Space` で子メニューを開いた。字幕と外部AXの両方で `By name` を確認した。Escを1回押すと `Sort options`、もう1回押すと `Demo Project` にフォーカスが戻った。別の試行では、`Include details` の実行で元の行に復帰することも確認した。 [VoiceOverの操作キー](https://support.apple.com/guide/voiceover/interaction-commands-cpvokys07/mac) · [独立デモの字幕・外部AXログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/desktop-platform-voiceover/demo-accept/>)

## ProducerのProject Tree

固定Releaseで `Windows Focus Baseline.pro` を開き、Project行のメニューを `VO+Shift+M` で開いた。ポインターと `VO+Shift+Fn+F5` で無効な `Paste` にVoiceOverカーソルを合わせると、「Paste、淡色表示」と表示された。`VO+Space` の後もメニューと無効状態は保たれた。

通常の方向キーで `Sort Tree` の子メニューを開くと、チェック付きの `by Filename` が字幕とAXの両方に出た。Esc 1回目で親メニューの `New...` に戻り、2回目で同じProject行に戻った。試験前後でProject一式のファイルはバイト一致した。 [署名済み試験候補のハッシュ、字幕、外部AXログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/desktop-platform-voiceover/product-final/>)

## 長いメニューのAXスクロール

製品と同じ保持型ポップアップを79項目で開き、VoiceOverの閲覧が公開済みの末尾で止まる状態を確認した。画面に収まらない同じ高さの項目にもスクロール矢印を表示し、上下の矢印を押下可能なAX要素として公開した。矢印の矩形はポインター操作と共有する。矢印が同じメニュー内に見えている間は、スクロールでAXの子要素を更新しても同じ要素を使う。 [ポップアップの実装](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

同じ高さの79項目で、`VO+下矢印` を使って初期表示の最後の `Command 56` まで進んだ。下のスクロール矢印で `Scroll Down` の字幕を確認し、`VO+Space` の押下では `Command 68` に移動した。別の試行では矢印に移動して待ち、VoiceOverのポインター追従が末尾までスクロールした後に `Command 79` の字幕とAXフォーカスを確認した。どちらの試行でもEscでメニューが閉じ、起点に戻った。 [矢印の押下](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/desktop-platform-voiceover/long-final/>) · [ポインター追従](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/desktop-platform-voiceover/long-wait/>)

項目の高さが混在する79行の回帰では、前回と同じ6つの状態で画面上の矩形とAXヒット判定の不一致が0件だった。4枚の比較画像は前回とそれぞれバイト一致した。下矢印のAX押下でオフセットは0から21 ptになり、新しく見えた行へフォーカスが移った。上矢印のAX押下で0 ptに戻った。動いている間は下矢印のAX要素が同一で、上矢印が消えた後とメニューを閉じた後は保持していた矢印への押下が拒否された。 [先行の座標検証](desktop-platform-panel-connection-2026-12-07.md#スクロールする行メニューの公開範囲)

固定版のProducer ReleaseはCTest 166件、macOSの独立接続はネイティブツリーとAccessKitの両方を含む17件が通過した。 [ビルド、CTest、画素照合と再現用ソース](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-09/desktop-platform-voiceover/>)
