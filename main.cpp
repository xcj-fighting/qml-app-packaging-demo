#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    // 加载 QML 模块中的 Main 组件
    engine.loadFromModule("PackagingDemo", "Main");

    // 判断是否加载成功
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}