# UIF-09-09　統合の完了条件と資料台帳の監査

第8節の完了判定を保留した。原版の102文書と2,702画像を固定コミットに照合し、画像ID、本文の行、既存ケース、証拠のハッシュをたどれる索引を作った。画像がある101文書のうち全掲載図の目視記録を確認できたのは87文書。14文書には未照合の図または全数の確認を裏付ける記録が残る。配布候補の構成・起動・試験とS1〜S6の受入は確認済みで、次はUIF-01-03の子窓整列を照合する。[監査集計](../../local/evidence/ui-fidelity/UIF-09-09/audit-summary.json) · [文書別索引](../../local/evidence/ui-fidelity/UIF-09-09/document-index.jsonl) · [画像ID別索引](../../local/evidence/ui-fidelity/UIF-09-09/image-index.jsonl)

## 原版資料と記録の範囲

台帳の版と割り当てをGitの `e48dba8d07ba` と `4eb821833a48` に照合した。後者の全102文書と2,702画像はcheckoutでコミットの内容と一致した。文書ごとの画像IDを重複排除すると2,707組。同梱アーカイブのNew Files図1点は4文書、Viewの図2点は各2文書に載る。原版の調査索引は収集条件、画面別の入口、原版での追試条件と保存場所を読み、画像なしの本文確認として台帳に記録した。[原版の調査索引](../../legacy/windows/docs/analysis/original-gui/README.md) · [監査前の台帳](../../local/evidence/ui-fidelity/UIF-09-09/register-before.md) · [集計コード](../../local/evidence/ui-fidelity/UIF-09-09/audit.py)

87文書のうち86文書には台帳に全数の分数表記があり、Runtime Script取込の残り1文書はUIF-07-335に図23の目視と全23枚の記録が明記されていた。台帳を23/23に揃え、原版保存物と `jzfr`、画面差の保留を引き継いだ。SEG-02はUIF-01-02で見たWindowメニュー図だけを1/11と明記した。Transport Optionsの `opt-168-final-view.jpg` は既存のView復元への引継ぎを維持する。[Runtime Script取込の最終画像](ui-fidelity-uif-07-335-2026-11-19.md) · [Windowメニューの先行照合](ui-fidelity-uif-01-02-2026-11-12.md) · [資料台帳](../plans/macos-original-gui-source-register.md)

948件のケース記録を索引化した。1,714画像はケース本文にファイル名があり、2,216画像は手元の証拠一覧に一致するSHA-256があった。どちらの手掛かりもない画像は277点で、文書単位の目視記録だけを持つ画像も含む。ファイル名・ハッシュ・一括目視の記述は、それぞれ該当する画像や記録への入口であり、個々の差分のMac受入はリンク先の実施範囲で判断する。原版本文の相対 `work/` 参照1,397箇所は、現checkoutで対象へ到達できなかった。保存物や録音の直接照合が必要なものは既存の保留理由を維持する。[ケース索引](../../local/evidence/ui-fidelity/UIF-09-09/case-index.json) · [画像ID別の記録リンク](../../local/evidence/ui-fidelity/UIF-09-09/image-index.jsonl)

| 続けて確認する資料 | 全数の記録が揃っていない文書 |
| --- | ---: |
| UIF-01の子窓の整列・移動・サイズ変更 | 1 |
| UIF-04のTransportと出力の原版Help、Transport Optionsの最後の図 | 2 |
| UIF-07のSegment Triggerの境界、同時発音、共有テンポ・和声とVariation | 8 |
| UIF-07のAudioPath DesignerのHelpと実機操作 | 2 |
| UIF-08の補助アプリ・導入の入口 | 1 |

## 配布候補と影響した経路

UIF-09-01とUIF-09-08のZIP、展開済みバイナリ、署名、各229ファイルのビルド入力の保存版を照合した。両候補は固定JUCE 9.0.5から構成し、macOS 15.6.1で起動した。UIF-09-01〜08の独立照合結果は既存の画面・保存・音声から再計算でき、記録と一致した。UIF-09-01ではビルド入力を当時のtarと照合し、現checkoutはUIF-09-08の入力と照合した。Release CTestは旧候補が147件、修正候補が148件。修正候補のcore ASan／UBSanは147件成功。[ケース結果の再計算](../../local/evidence/ui-fidelity/UIF-09-09/recheck-cases.log) · [UIF-09-01の候補](ui-fidelity-uif-09-01-2026-11-19.md) · [UIF-09-08の候補](ui-fidelity-uif-09-08-2026-11-19.md)

候補間の差はProjectの参照の初回読み込み・再試行、Treeから開く操作とScript Refresh、それを検証する試験の計5ファイルだった。S1〜S4の保存済みProjectのコピーを両候補の展開先から開き、対象のTimelineとTreeを採取した。0 tickからの48 kHz範囲WAVはS1で192,000、S2で768,000、S3で96,000、S4は内蔵／外部それぞれ192,000 frames。5本すべてが候補間と先行の受入WAVで全バイト一致し、コピーの内容を保持した。最初のS1比較は他ケースと同じStandard Stereoを指定したため以前の受入WAVと設定差があった。指定を外して元の初期値に揃え、両候補で取り直した。[実行条件・出力の照合](../../local/evidence/ui-fidelity/UIF-09-09/release-load.json) · [S1の画面](../../local/evidence/ui-fidelity/UIF-09-09/release-load/s1/08/timeline.png) · [S2の画面](../../local/evidence/ui-fidelity/UIF-09-09/release-load/s2/08/timeline.png) · [S3の画面](../../local/evidence/ui-fidelity/UIF-09-09/release-load/s3/08/timeline.png) · [S4の画面](../../local/evidence/ui-fidelity/UIF-09-09/release-load/s4-external/08/timeline.png)

S1〜S4の操作全体はUIF-09-01のRelease GUIの記録、修正候補での今回の再試験はProjectの読み込み・Timelineと範囲WAV。S2の演奏SMFは先行ケースでの検証範囲に留まる。S5／S6ではUIF-09-08で修正の影響を受ける欠落・復元・保存・別起動・演奏を再試験し、通知、直接・SendのPCM、Birdの個別停止、別GUIDと連番衝突の拒否を確認済み。今回の範囲書き出しと先行のCore Audio callback、未検証の音響録音・聴取、物理MIDIは別々に扱う。[S2のWAVとSMF](ui-fidelity-uif-09-03-2026-11-19.md) · [修正候補のS5／S6再試験](ui-fidelity-uif-09-08-2026-11-19.md)

## 第8節の判定と再開点

| 完了条件 | 監査の結果 |
| --- | --- |
| 102文書・2,702画像と差ごとの結論 | 資料とケースの索引は作成済み。14文書の画像記録、資料の揃った文書に残る個別操作、保留の根拠が残る。完了判定は保留。 |
| 主要導線、通常・狭幅・キー操作 | S1〜S6と各ケースの受入を確認。共通部品では2子窓の上下・左右・重ね整列の条件別比較が不足。代表試験で保存・再読込・演奏を壊していた復元済みSceneのTree入口はUIF-09-08で修正済み。 |
| 配布候補と検証の範囲 | 旧候補でS1〜S6のRelease GUI、修正候補で影響したProject読み込みとS5／S6の演奏を照合済み。音響・物理機器はR0-04とR3-03へ引き継ぐ。 |
| 第11節への引継ぎ | GUIの残りと並行可能な再構築、機器待ちを第11節に記録した。GUI照合を続け、完了条件の根拠を揃えた段階で再監査する。 |

次の1ケースはUIF-01-03。SEG-02の整列図02・03・05・07を中心に、2文書の表示位置、アクティブ文書とフォーカス、1280／900 ptとキー入力、保存物の保持を照合する。[次の原版資料](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md#整列) · [再構築計画の第11節](../plans/directmusic-producer-macos-reconstruction-plan.md#11-次の具体的な作業と後続計画への接続)
