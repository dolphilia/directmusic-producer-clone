# UIF-06-76 別起動後のChord/Scale・転回・Track Key

## 原版と比較入力

O。図88では保存して別起動した後のChord/Scaleに `2Db`・M・Flatsと4段の鍵盤が戻る。図97では第4段のNextを1回押すと同じ転回候補が出て、Legal?は第4段だけオフ。図92ではChord Track PropertiesのKeyに `Db`・`1 b's` が戻る。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#別起動と保存値) · [図88](../../legacy/windows/docs/analysis/original-gui/figures/harm-88-chord-reopened.jpg) · [図97](../../legacy/windows/docs/analysis/original-gui/figures/harm-97-reopened-inversion-legal-off.jpg) · [図92](../../legacy/windows/docs/analysis/original-gui/figures/harm-92-chord-key-reopened.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-76/reference.sha256)

L。UIF-06-75の合成Project2の保存版を複製し、macOS 15.6.1のReleaseで1280／900 pt、子窓最大化、停止中のSegment1を使った。修正前の別起動ではトラックの `Db`・`1 b's` と4段の構成音は戻り、Chord/Scaleの表記はSharpsの `2C#` になった。[保存版](ui-fidelity-uif-06-75-2026-11-16.md#画面と保存値) · [修正前のChord/Scale](../../local/evidence/ui-fidelity/UIF-06-76/baseline-initial-properties.jpg) · [修正前のTrack Key](../../local/evidence/ui-fidelity/UIF-06-76/baseline-restored-key.jpg)

## 表記の復元と独立性

L・I。既存のSegmentの表示設定にChordのFlatsを保存した。ProjectファイルとSegmentファイルのパスの組で識別し、Timelineの拍ラベルとChord/Scaleで同じ設定を使う。項目がない既存の設定はSharpsとして読む。原版の表記の保存形式は手元の資料で特定できなかったため、Macでは従来の表示単位を引き継いだ。[設定の保存と読取](../../apps/desktop/src/Main.cpp#L2587) · [Timelineへの復元](../../apps/desktop/src/editors/Timeline.cpp#L7538) · [1280 ptの設定](../../local/evidence/ui-fidelity/UIF-06-76/wide-authored.settings)

L。両幅で第2小節第2拍のイベントをFlatsにし、通常終了した。起動引数で文書を指定せず、別PIDで同じProject2を復元した。選び直さずに拍ラベル `2DbM` が表示され、F11で `2Db`・M・Flats・第4段のE2が戻った。終了前と復元後の同じ拍を含む画面範囲は両幅とも差分0画素。Chord Inversionではルート位置から始まり、第4段のNext1回で右鍵盤の同じ候補だけLegal?がオフだった。トラック見出しからF11でKeyを開くと `Db`・`1 b's` が戻った。[復元した拍ラベル](../../local/evidence/ui-fidelity/UIF-06-76/wide-restored-label-detail.png) · [900 ptのChord/Scale](../../local/evidence/ui-fidelity/UIF-06-76/narrow-relaunch-properties.jpg) · [第4段のLegal?](../../local/evidence/ui-fidelity/UIF-06-76/narrow-relaunch-next.jpg) · [Track Key](../../local/evidence/ui-fidelity/UIF-06-76/narrow-relaunch-track-key.jpg)

L。別の設定コピーで、同じProject2のイベント表記をFlatsからSharpsへ戻して通常終了した。次のPIDでイベントは `2C#`・Sharps、トラックは `Db`・`1 b's` のままだった。[Sharpsへ戻した別起動](../../local/evidence/ui-fidelity/UIF-06-76/wide-sharps-relaunch-properties.jpg) · [同じ起動のTrack Key](../../local/evidence/ui-fidelity/UIF-06-76/wide-sharps-relaunch-track-key.jpg)

## 保存値と判定

L。両幅とも作業前後でProject2.pro、Segment1.sgp、Segment2.sgpの全バイトと更新時刻が一致した。独立したRIFF読取でgroup 1、3840 tickのM、4段のroot 13、第4段の転回 `0x00ff0ff0` と、Track Key `0x01000b5a` を照合した。Release CTestは145件すべて成功。[設定・PID・RIFFの照合](../../local/evidence/ui-fidelity/UIF-06-76/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-76/ctest-release.log)

図88・97・92を目視し、Chord資料の累計22／22。同じMacのProject／Segmentの再読込で、イベント表記・鍵盤・転回とトラックKeyの復元を修正して受入。原版の生SGPでの表記の保存方式、複数Chordでの表記の単位や移動したProjectでの挙動、Chord/Scaleの試聴・補助ボタンと外観の細部は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
