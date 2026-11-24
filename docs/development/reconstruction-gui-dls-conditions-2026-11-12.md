# GUI-05C DLS Conditionsの試聴

後続のR7候補で、通常再生と範囲WAVにも条件評価を接続した。[Transportと書き出しの検証](reconstruction-r7-dls-transport-2026-11-12.md)

2026-11-12（日本時間）。コミット `e48dba8` の原版撮影（O）で確認できる、Wave/MIDI Exportの下の試聴先選択と3つのボタンをMac Releaseに追加した。Viewの `DLS Conditions (Audition)` から表示する。原版で編集ダイアログの実操作を確認できる資料がないため、追加・削除・編集の各ボタンと入力項目はMacで決めた（I）。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [原版のView観測](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md) · [DLSエディターの観測](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md)

## 試聴の規則

- Mac Software Synthesizerは現在のCore Audio出力レートを条件評価に使い、DLS Level 1／2の完全対応の照会には偽を返す。任意の試聴先を登録し、名前・再生レート・想定するDLS Levelを編集できる。試聴先はアプリの `View.settings` に保存する。実際の発音にはMacのCore Audioと既存のPCMレンダラーを使う。
- DLS Designerと、BandでDLSを割り当てたSequence鍵盤の試聴で、Collection・Region・Articulationの `cdl ` を評価する。条件が偽または解決不能のRegionは試聴で無音になり、対象のRegionをエディターで選んで状態を確認できる。条件を解決できないArticulationは適用せず、画面で通知する。Wave単体の試聴は素材のPCMを再生する。式・Region番号・PCM・参照の保存値は評価によって変化しない。[DLS Level 2](https://midi.org/dls-level-2) · [Windows SDKの演算子とGUID](https://raw.githubusercontent.com/microsoft/win32metadata/main/generation/WinSDK/RecompiledIdlHeaders/shared/dls2.h) · [Sonivoxのオペランド順](https://android.googlesource.com/platform/external/sonivox/+/f333a822c38c3d92f40e8f1686348e6a62c291/arm-wt-22k/lib_src/eas_mdls.c#2229)
- 今回は登録した試聴先の条件を上記の鍵盤操作に接続した。通常のTransport・演奏書き出しへの条件適用、CDL式そのものの編集、機種固有の照会は今回の対応範囲外。試聴先で値を持たないGUIDへの直接照会は解決不能として表示し、`QUERYSUPPORTED` では偽を返す。既知の論理項だけで結果が決まる場合はその結果を使う（I）。[条件評価](../../modules/formats/src/dls_conditions.cpp) · [試聴経路](../../apps/desktop/src/playback/DlsPlayback.cpp)

## Releaseでの照合

S3の作業用Projectを複製し、DLSのGUIDを維持して3つの合成PCMを持つCollectionを作った。RegionはすべてMIDI鍵60。`DLSID_SamplePlaybackRate == 48000` に330 Hz、否定式に550 Hz、未知のGUID照会に770 HzのPCMを割り当てた。48 kHz／256 framesのCore Audio出力でViewの切替から始め、DLS Designerの同じ鍵を操作した。WAVの発音区間と周波数を独立に計算した。[合成素材の生成コード](../../local/evidence/gui05c-conditions/fixture.cpp) · [独立照合結果](../../local/evidence/gui05c-conditions/verified.json)

| 操作 | 画面と収録PCM |
| --- | --- |
| 内蔵シンセの試聴先 | 1 Regionが適合し、鍵60で330.0049 Hzが発音した |
| 44.1 kHzの試聴先を追加して同じ鍵を試聴 | 550.0143 Hzが発音した。Core Audio出力は48 kHz |
| 48 kHzへの編集を取り消し、偽のRegion 1と未知のRegion 3を選択 | 44.1 kHz設定を保持し、それぞれ `condition false` と `unresolved` を表示した。2つの発音区間の後に音は加わらなかった |
| Save Projectと別起動、再試聴、無変更保存 | Viewの表示と44.1 kHzの選択が復元され、550.0143 Hzを再収録した。選択欄から内蔵シンセと登録した試聴先を切り替えられた |

保存前後でDLS全体のSHA-256が一致した。3つの `cdl `、各48,000 frameのPCM、Bandの参照先を保持した。Projectでは作業コピーのCollection名とファイル情報が更新された。Core Audio callbackでは初回49,438、別起動24,719のDLS framesを数えた。Wave framesは両方で0だった。収録先パネルから返ったWAVは検証用フォルダへ複製した。[照合スクリプト](../../local/evidence/gui05c-conditions/verify.py) · [再起動後のcallback値](../../local/evidence/gui05c-conditions/verified-reopen.json)

Debug／ReleaseのCTest各143件、core ASan／UBSan 142件が成功した。自動試験では、Collection条件とRegion条件、未知GUIDと照会ガード、演算順と不正データ、Articulation、Sequence鍵盤でのPCMと通知、DLS全体の無変更を確認した。実機での確認はMacのGUI・Core Audio callbackとWAV収録まで。原版での条件評価、スピーカーからの音響録音・聴取、物理MIDI機器での試験は未確認。[DLS自動試験](../../tests/dls_edit_tests.cpp) · [残るR7の受入](../plans/directmusic-producer-macos-reconstruction-plan.md#r7統合と近似版の確定)
