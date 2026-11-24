# UIF-04-50 収録後のProjectの復元

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `out-131-discard-sfxcow.jpg`（462×117 px） | 「The Audiopath 'APFarm1.aup' has been modified. Save changes?」と黄色い警告アイコン。左からYes、Yes All、No、No All、Cancel。ポインターはNo。画像名はSfxCowを含むが、写っている確認対象はAPFarm1。 |
| `out-138-view-restored.jpg`（294×279 px） | 再読込後のView。Project Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目にチェック。Transport Options、Secondary Segment Toolbar、Wave/MIDI Export Toolbarはオフ。 |

本文ではSfxCowとAPFarm1の保存確認でそれぞれNoを選択した。既定AudioPathをStandard Stereo & Reverbに戻し、作業Projectを同じウィンドウで開き直した。作業側のPROは更新され、両文書を含む各素材はハッシュ一致と記録されている。[原版のAudioPath保存確認](../../legacy/windows/docs/analysis/original-gui/figures/out-131-discard-sfxcow.jpg) · [原版のView](../../legacy/windows/docs/analysis/original-gui/figures/out-138-view-restored.jpg) · [原版の復元手順](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#復元と次の確認)

L。macOS 15.6.1、Retina 2×のReleaseを1280×828 ptと900×828 ptで操作した。UIF-04-49で使ったProjectの作業コピーで、Segmentの埋め込みAudioPathをオン、外部AudioPathの名前を一時名へ変更した。変更前は、2文書を変更するとClose ProjectからSave／Discard／CancelのProject単位の確認が出た。[変更前の一括確認](../../local/evidence/ui-fidelity/UIF-04-50/before-close.jpg)

Close Projectでは、保存済みProjectの独立した変更をProject内の文書順に確認するようにした。原版に合わせた5ボタンの確認は幅459 ptで、初期フォーカスはYes。TabとEnterで選び、EscまたはCancelで終了操作を取り消せる。Noは1件、No Allは残りを破棄し、Yes／Yes Allで選んだ文書と対応するProject参照を既存の保存処理でまとめて確定する。選択が終わるまで書き込まず、途中のCancelでは編集を保持する。Project自体に変更がある場合や参照更新を伴う場合は従来の一括確認を使う。原版の確認順は掲載画像からは確定できない。Macのタイトルバー、文字、画面全体の高さ128 ptと、再読込後のView末尾にあるZoom In／Zoom Out／Transportに差が残る。[MacのAudioPath確認](../../local/evidence/ui-fidelity/UIF-04-50/main-audiopath-dialog.jpg) · [MacのView](../../local/evidence/ui-fidelity/UIF-04-50/main-view-detail.jpg)

通常幅ではSegmentのNoを選ぶとAudioPathの確認が出た。そこでEscを押すとProjectの未保存表示と両文書の未保存変更が残った。改めてNoを2回選び、空のTreeから同じPROを開き直した。900 ptではYesからTabを3回押してNo Allへ進み、Enterで両文書を破棄した。両幅とも保存済みのチェックのオフ、AudioPathの名前とFileOutput1、Viewの標準4項目、Standard Stereo & Reverbの設定を確認した。破棄したMac側の試行ではPROも含め4ファイルが全バイト一致した。通常幅で再読込後に再生し、48 kHzのCore Audio callbackで発音、FileOutputバッファー0件、1.449875秒での自然終了を確認した。[通常幅の再読込](../../local/evidence/ui-fidelity/UIF-04-50/main-reopened-audiopath.jpg) · [狭幅のView](../../local/evidence/ui-fidelity/UIF-04-50/narrow-reopened-view.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-50/ax.json)

別の作業コピーでYesの後にCancelを選ぶと4ファイルともハッシュが一致した。SegmentをNo、AudioPathをYesにするとAUPとその参照を持つPROだけが変わり、再読込でAudioPathの新しい名前とSegmentの保存済みチェック値を確認した。最終ReleaseのYes Allでは、両文書の変更を保存し、同じProjectで両方を再読込できた。Release CTest 145件成功。既存の `project_session` に選択保存と未選択文書のチェックポイントの検査を追加した。UIF-04-50は修正して受入。UI13のSecondary／書き出し実機資料45枚の確認を完了し、次はSynth StatusとOutput Statusの実機資料へ進む。[ハッシュ・画面・callbackの照合](../../local/evidence/ui-fidelity/UIF-04-50/verification.txt) · [最終ReleaseのYes All](../../local/evidence/ui-fidelity/UIF-04-50/final-ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-50/ctest-release.log)
