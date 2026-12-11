"""Create a disposable pre-UI benchmark source tree; never modify the preserved source."""
import argparse
from pathlib import Path
import shutil

parser = argparse.ArgumentParser()
parser.add_argument('preserved_source', type=Path)
parser.add_argument('output', type=Path)
args = parser.parse_args()
shutil.copytree(args.preserved_source, args.output,
                ignore=shutil.ignore_patterns('.git', 'build*', 'dist', 'private', '__pycache__'))
current = Path(__file__).with_name('stream_benchmark.cpp').read_text(encoding='utf-8')
current = current.replace('#include "gui/appearance.h"\n', '')
current = current.replace('#include "gui/windowframe.h"\n', '')
current = current.replace('    qmlRegisterType<akrion::gui::WindowFrame>("Akrion.Window", 1, 0, "WindowFrame");\n', '')
current = current.replace('    gui::Appearance preferences(home.path());\n', '')
current = current.replace('        qmlRegisterSingletonInstance("Akrion.Ui", 1, 0, "Preferences", &preferences);\n', '')
current = current.replace('        engine->addImportPath("qrc:/qt/qml");\n', '')
current = current.replace('        QObject::connect(window,', '        window->resize(1280,800);\n        QObject::connect(window,', 1)
(args.output/'tests/stream_benchmark.cpp').write_text(current, encoding='utf-8')
with (args.output/'CMakeLists.txt').open('a', encoding='utf-8') as f:
    f.write('''
target_link_libraries(akrion-stream-benchmark PRIVATE Qt6::Qml Qt6::QuickControls2)
qt_add_resources(akrion-stream-benchmark baseline_shell PREFIX "/qml" FILES qml/Shell.qml)
add_dependencies(akrion-stream-benchmark akrion-serial akrion-algorithms akrion-ndjson akrion-waveform akrion-records akrion-fixture)
''')
print(args.output.resolve())
