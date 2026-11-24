# UIF-06-75 Chord TrackのKey RootとKey Signature

## 原版と比較入力

O。図51ではChord Track PropertiesのKey Rootの上スピンを1回押して `C#` になり、その文字列が全選択される。調号は `0 #'s`。図53では `b's` がオン、ルートは `Db`、Key Signatureは `1 b's` で数値1が全選択される。本文では既存イベントの `2DbM` が同じ拍に残る。本文と2図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#トラックの-key-とイベントの設定) · [図51](../../legacy/windows/docs/analysis/original-gui/figures/harm-51-key-root-sharp.jpg) · [図53](../../legacy/windows/docs/analysis/original-gui/figures/harm-53-key-signature-one-flat.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-75/reference.sha256)

L。UIF-06-74の閲覧で変化のなかった合成Project2を各幅で複製した。macOS 15.6.1、1280／900 pt、子窓最大化、停止中のSegment1を使い、UIF-06-74と同じReleaseの実行ファイルで検証した。開始時にイベント側のFlatsを選び、第2小節第2拍の `2DbM` を採取した。[前ケースの入力](ui-fidelity-uif-06-74-2026-11-16.md#保存値と判定) · [実行ファイルと入力の照合](../../local/evidence/ui-fidelity/UIF-06-75/verification.json)

## 画面と保存値

L。両幅でChord行の見出しからF11、Keyの順に開いた。Key Rootの上スピン1回で `C#`・`0 #'s`、次に `b's` で `Db`・`0 b's`、Key Signatureの上スピン1回で `Db`・`1 b's`。上スピンでは更新した欄の全選択を確認した。各段階で文書を保存し、以下の値を独立したRIFF読取で確認した。[Root変更](../../local/evidence/ui-fidelity/UIF-06-75/wide-root-up.jpg) · [表記切替](../../local/evidence/ui-fidelity/UIF-06-75/wide-spelling-flat.jpg) · [900 ptの1フラット](../../local/evidence/ui-fidelity/UIF-06-75/narrow-signature-one-flat.jpg)

| 段階 | `crdh` | ルート | 調号の音高クラス |
| --- | --- | --- | --- |
| 入力 | `0x00000ab5` | C | C・D・E・F・G・A・B |
| ルート変更後と表記切替後 | `0x01000d5a` | C#／Db | C・D・E・F・G・A・B |
| 1フラット保存後 | `0x01000b5a` | Db | C・D・E・F・G・A・Bb |

L。ルート変更後と表記切替後のSGPは全バイト一致した。最終SGPと入力との差は `crdh` 内の3バイト。グループ1、`crdb` の名前M、3840 tick、4段の音高と第4段の転回 `0x00ff0ff0`、他の8トラックを保持した。Segment2.sgpは全バイトと更新時刻が一致し、Project2.proの差はSegment1参照の更新時刻のみだった。両幅の最終Segment1.sgpは全バイト一致した。[保存値の照合](../../local/evidence/ui-fidelity/UIF-06-75/verification.json)

L。イベント側へ戻るとM・`2Db`・Flatsと4段の鍵盤が残り、Chord Inversionの第4段のNextでは保存済み候補のLegal?だけがオフ。変更前後の `2DbM` セルを含む画像の比較は両幅とも差分0画素だった。同じプロセスでトラックのKeyに戻ると `Db`・`1 b's` を保持した。Release CTestは145件すべて成功。[変更後の拍ラベル](../../local/evidence/ui-fidelity/UIF-06-75/wide-event-after-label-detail.png) · [イベント側の転回](../../local/evidence/ui-fidelity/UIF-06-75/narrow-event-inversion-saved.jpg) · [トラックへの復帰](../../local/evidence/ui-fidelity/UIF-06-75/narrow-track-return-key.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-75/ctest-release.log)

## 判定

図51・53を目視し、累計19／22。既存の実装でRoot、表記、調号の編集と保存、イベントからの独立を確認して受入。原版の生SGPとの直接比較、フォーカス色などの外観差、別起動での復元は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
