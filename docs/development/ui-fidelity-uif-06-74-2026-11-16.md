# UIF-06-74 Chord Track PropertiesのGroup・Flags・Key

## 原版の資料と比較入力

O。図49はChord行の見出しからF11で開いたChord Track Properties。Track Group Assignment、Flags、Keyの3タブがあり、Groupは横8列・縦4行で1〜32、1だけがオン。図54ではPlaybackのEnable ControlとSend Notificationsがオン。Enable Playは灰色で、Enable Controlに点線のフォーカスがある。図50ではKey Rootが `C`、Key Signatureが `0`、`#'s` が選択され、ルートのCが青で全選択される。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#トラックの-key-とイベントの設定) · [図49](../../legacy/windows/docs/analysis/original-gui/figures/harm-49-chord-track-group.jpg) · [図54](../../legacy/windows/docs/analysis/original-gui/figures/harm-54-chord-track-flags.jpg) · [図50](../../legacy/windows/docs/analysis/original-gui/figures/harm-50-chord-track-key.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-74/reference.sha256)

L。UIF-06-73でHideをUndoして保存した合成Project2を複製した。macOS 15.6.1のReleaseで1280／900 pt、子窓最大化、Sequence 3行を折り畳んだ停止中のSegment1を使った。修正前はChord見出しでタイトルがChord Track Propertiesになっても、最初はChord/Scaleとイベント向けの説明が表示された。旧TrackタブではTrack GroupsとKey Root・Key Scaleを数値欄に入力する形だった。[比較入力](ui-fidelity-uif-06-73-2026-11-16.md#保存再読込と判定) · [修正前の初期タブ](../../local/evidence/ui-fidelity/UIF-06-74/baseline-properties.jpg) · [修正前のTrackタブ](../../local/evidence/ui-fidelity/UIF-06-74/baseline-track.jpg)

## 3タブの表示とイベントへの復帰

L。Chord見出しのPropertiesを391×200 ptのモデルレス3タブにした。寸法は原版96 DPIの391×200 pxを論理ptに対応させた。両幅で見出しをクリックしてF11を押し、1〜32が8列×4行で並び、1だけオンであることを確認した。FlagsではPlayback、Control、Compose、Transitionの配置と、Enable Control・Send Notificationsのチェック、Enable Playの灰色、Enable Controlへのフォーカスを照合した。合成SGPのChordトラックに `trkx` はなく、2つのチェックは既存の既定値の読取に基づく。タブを開くだけで `trkx` は追加されなかった。[900 ptのGroup](../../local/evidence/ui-fidelity/UIF-06-74/narrow-group.jpg) · [1280 ptのFlags](../../local/evidence/ui-fidelity/UIF-06-74/wide-flags.jpg) · [Flags Tabの同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/flagstab.htm) · [SDKのTrack Extras](https://learn.microsoft.com/en-us/previous-versions/ms808211%28v%3Dmsdn.10%29)

L。Keyでは `C`、`0 #'s`、両欄の上下スピン、`#'s` の選択、ルート欄のCの全選択を両幅で確認した。旧数値欄とScale鍵盤はKey内の下方から参照できる。トラックの窓を閉じ、第2小節第2拍を選んでF11を押すとイベント用の2タブが開いた。Mと `2C#` を確認し、イベント側でFlatsを選んで `2Db` と4段の鍵盤を照合した。Chord Inversionでは第4段のNextの候補だけLegal?がオフになり、他の3段はオンだった。[900 ptのKey](../../local/evidence/ui-fidelity/UIF-06-74/narrow-key.jpg) · [イベント側に戻った画面](../../local/evidence/ui-fidelity/UIF-06-74/narrow-event-flats.jpg) · [転回候補の保持](../../local/evidence/ui-fidelity/UIF-06-74/narrow-inversion-saved.jpg) · [パネルの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2259)

## 保存値と判定

L。両幅とも閲覧とタブ切替の前後で、Project2.pro、Segment1.sgp、Segment2.sgpの全バイトと更新時刻が一致した。Segment1のChord Trackはgroup 1、`crdh` は `0x00000ab5`、イベントは3840 tickのM、4段のroot 13と第4段の転回 `0x00ff0ff0` を保持した。Release CTestは145件すべて成功。[RIFF・画面・プロセスの照合](../../local/evidence/ui-fidelity/UIF-06-74/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-74/ctest-release.log)

図49・54・50を目視し、累計17／22。3タブの初期表示、主要なチェック、入力フォーカス、イベントへの復帰、ファイルの保持を修正して受入。Audition (Design) OnlyとTransitionの入口はMacで灰色。これらの操作と演奏への反映、Key編集の保存値、原版の生SGPおよび外観の細部は後続で照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
