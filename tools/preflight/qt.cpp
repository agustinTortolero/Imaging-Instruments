#include <QApplication>
#include <QLabel>
int main(int argc, char **argv) {
    QApplication app(argc,argv);
    QLabel label("Imaging");
    return label.text() != "Imaging";
}
