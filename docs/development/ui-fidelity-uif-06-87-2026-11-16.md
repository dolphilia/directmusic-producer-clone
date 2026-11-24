# UIF-06-87 Signpost TrackのActivity Level

## 原版と比較入力

O。図57は391×200 pxの `Signpost Track Properties` の `Audition Settings`。左上の `Activity Level` 枠に青いフォーカスで `Bypass Activity` が表示される。図58の99×57 pxの一覧は上から `High`、`Medium High`、`Medium Low`、`Low`、`Bypass Activity`。図90では別起動後に `Medium High` が選ばれている。本文はデザイン用 `pspd` の値1を記録する。本文と3枚のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#保存と別起動) · [図57](../../legacy/windows/docs/analysis/original-gui/figures/harm-57-signpost-activity.jpg) · [図58](../../legacy/windows/docs/analysis/original-gui/figures/harm-58-signpost-activity-options.jpg) · [図90](../../legacy/windows/docs/analysis/original-gui/figures/harm-90-signpost-activity-reopened.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-87/reference.sha256)

L。UIF-06-86のProject2を幅ごとに複製した。入力はSignpost TrackのGroup 1、第2小節にF・Cadenceオン、時刻0にChordmap1の参照があり、`pspd` は省略されている。変更前の通常幅では `Bypass Activity` が読み取り表示だった。閲覧後の比較コピーは4ファイルの全バイト・更新時刻が入力と一致した。[比較入力](ui-fidelity-uif-06-86-2026-11-16.md#保存値と判定) · [変更前のActivity Level](../../local/evidence/ui-fidelity/UIF-06-87/baseline-activity.jpg)

## 一覧と確定操作

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で照合した。ヘッダーを選んでF11を押し、`Audition Settings` に入ると左上の枠に初期値が出た。原版の図を参考に、既存のProducer用コンボを使って5行の一覧を99×57 ptで表示した。通常幅はHome／下矢印で `Medium High` に移り、Escで取り消して `Bypass Activity` に戻った。F4で開き直し、Enterで確定した。狭幅では候補をクリックして確定した。[通常幅の初期表示](../../local/evidence/ui-fidelity/UIF-06-87/wide-before-activity.jpg) · [狭幅の5候補](../../local/evidence/ui-fidelity/UIF-06-87/narrow-choices.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-06-87/wide-cancelled.txt) · [枠とコンボの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2420)

## 保存値、和声生成と判定

L。両幅でSegment1とProject2を保存して通常終了し、`--open` の指定を省いて別プロセスで開いた。F11から再び `Audition Settings` に入ると `Medium High` が表示され、一覧の2行目が選択済みだった。狭幅ではセルにも戻り、F・Cadenceオンを再確認した。独立したRIFF読取ではSignpost Trackに追加した `pspd` のペイロード4バイトが値1。ほかの変更はRIFFのサイズ欄で、Groupマスク1、`trkx` の省略、`sgnp` の3072 clocksと `0x00008020`、Chordmap参照と他8トラックの全バイトが一致した。PROはSegment1の時刻とサイズ欄のみが更新された。別起動前後で各幅4ファイルの全バイト・更新時刻が一致した。[狭幅の別起動](../../local/evidence/ui-fidelity/UIF-06-87/narrow-reopened-activity.jpg) · [別起動後の候補](../../local/evidence/ui-fidelity/UIF-06-87/narrow-reopened-choices.txt) · [保存と別起動の検証](../../local/evidence/ui-fidelity/UIF-06-87/verification.json)

I。新規の `pspd` は先頭に4バイトのlittle-endian値を置く。High〜Lowを0〜3、明示的なBypassを4として扱い、フィールド省略時はBypassを表示する。既存データでは2バイトまたは4バイト以上を読み取り、既知の値の編集で幅と末尾を保持する。解釈できない値は読み取り表示で保持する。0〜3の密度順はSDKの記述を参照した。値1以外のProducer側の格納と原版のフィールド幅は推定。[SDKのComposerと和声変化の頻度](https://documentation.help/DirectMusic/idirectmusiccomposer8composesegmentfromtemplate.htm) · [保存形式の実装](../../modules/formats/src/signpost.cpp#L92)

L。選択したSignpost TrackのActivityを既存のCompose Chordsの密度指定に渡した。テスト用の同じChordmap・Pattern・seedで保存して開き直し、Highで中間コードが768 clocks、Medium Highで1536 clocksに入ることを確認した。Release CTest 145件成功。[和声生成への接続](../../apps/desktop/src/playback/SegmentPlayback.cpp#L828) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-87/ctest-release.log)

図57・58・90を目視し、資料は累計27／31。初期値、5候補、確定・取消し、保存と別起動を修正して受入。原版生SGPとの直接比較、原版での他の格納値と出力形式、原版とMacの生成結果・外観の細部は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
