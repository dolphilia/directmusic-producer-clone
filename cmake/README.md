# 共通CMake設定

複数ターゲットで共有する依存物の接続、警告、コンパイル設定を置く。

現在のC++20設定とターゲット構成はルートの[CMakeLists.txt](../CMakeLists.txt)、共通警告は[ProducerWarnings.cmake](ProducerWarnings.cmake)にある。旧WindowsのCMakeは[独立した旧作業ルート](../legacy/windows/CMakeLists.txt)にある。
