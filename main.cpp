#include <QtWidgets>
#include <cmath>
#include <algorithm>
#include <climits>
#include <vector>
#include <functional>
#include "Dijkstra.h"
#include <iostream>
using namespace std;

// Draws the graph and the current state of the animation
class GraphView : public QWidget {
public:
    const Graph& g;
    vector<long long> dist;   // distances shown under the vertices
    vector<char> visited;
    vector<int> path;
    int current = -1;              // vertex being processed (orange)
    int edgeA = -1, edgeB = -1;    // edge being relaxed (blue)

    explicit GraphView(const Graph& graph) : g(graph) { setMinimumSize(480, 420); }

    void reset() {
        dist.assign(g.size(), LLONG_MAX);
        visited.assign(g.size(), 0);
        path.clear();
        current = edgeA = edgeB = -1;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        const int n = g.size();
        if (n == 0) return;
        if ((int)dist.size() != n) reset();
        const double radius = std::min(width(), height()) / 2.0 - 45;
        auto pos = [&](int i) {
            double a = 2 * 3.14159265358979 * i / n;
            return QPointF(width() / 2.0 + radius * std::cos(a),
                height() / 2.0 + radius * std::sin(a));
            };
        auto same = [](int a, int b, int x, int y) { return (a == x && b == y) || (a == y && b == x); };
        auto onPath = [&](int a, int b) {
            for (size_t i = 1; i < path.size(); ++i)
                if (same(path[i - 1], path[i], a, b)) return true;
            return false;
            };
        for (int u = 0; u < n; ++u)
            for (const EdgeNode* e = g.edges(u); e; e = e->next) {
                if (e->to < u) continue;
                QPen pen(QColor("#adb5bd"), 2);
                if (onPath(u, e->to)) pen = QPen(QColor("#e03131"), 5);
                else if (same(edgeA, edgeB, u, e->to)) pen = QPen(QColor("#1971c2"), 5);
                p.setPen(pen);
                p.drawLine(pos(u), pos(e->to));
                QPointF at = pos(u) * 0.6 + pos(e->to) * 0.4;
                QRectF box(at.x() - 15, at.y() - 10, 30, 20);
                p.fillRect(box, Qt::white);
                p.setPen(Qt::black);
                p.drawText(box, Qt::AlignCenter, QString::number(e->weight));
            }
        for (int i = 0; i < n; ++i) {
            QColor fill("#d0ebff");                       // not visited yet
            if (visited[i]) fill = QColor("#b2f2bb");     // finalised
            if (i == current) fill = QColor("#ffa94d");   // being processed
            p.setPen(QPen(QColor("#1c4e80"), 2));
            p.setBrush(fill);
            p.drawEllipse(pos(i), 22, 22);
            p.setPen(Qt::black);
            p.drawText(QRectF(pos(i).x() - 22, pos(i).y() - 22, 44, 44),
                Qt::AlignCenter, QString::fromStdString(g.name(i)));
            QString d = dist[i] == LLONG_MAX ? QString(QChar(0x221E)) : QString::number(dist[i]);
            p.setPen(QColor("#c92a2a"));
            p.drawText(QRectF(pos(i).x() - 30, pos(i).y() + 24, 60, 18), Qt::AlignCenter, "d=" + d);
        }
    }
};

class MainWindow : public QWidget {
    Graph graph;
    GraphView* view = new GraphView(graph);
    QLineEdit* from = new QLineEdit;
    QLineEdit* to = new QLineEdit;
    QSpinBox* weight = new QSpinBox;
    QComboBox* source = new QComboBox;
    QComboBox* target = new QComboBox;
    QSlider* delay = new QSlider(Qt::Horizontal);
    QPushButton* pauseBtn = nullptr;
    QPlainTextEdit* output = new QPlainTextEdit;
    QTimer* timer = new QTimer(this);
    Result res;
    size_t idx = 0;
    bool active = false;   // an animation has been prepared

    QString label(int v) const { return QString::fromStdString(graph.name(v)); }

    void refresh() {
        timer->stop();
        active = false;
        int s = source->currentIndex(), t = target->currentIndex();
        source->clear();
        target->clear();
        for (int i = 0; i < graph.size(); ++i) {
            source->addItem(label(i));
            target->addItem(label(i));
        }
        source->setCurrentIndex(s >= 0 && s < graph.size() ? s : 0);
        target->setCurrentIndex(t >= 0 && t < graph.size() ? t : graph.size() - 1);
        view->reset();
        output->clear();
    }

    void editEdge(bool add) {
        QString a = from->text().trimmed().toUpper();
        QString b = to->text().trimmed().toUpper();
        if (a.isEmpty() || b.isEmpty() || a == b) {
            QMessageBox::warning(this, "Input", "Enter two different vertex names.");
            return;
        }
        int u = graph.vertex(a.toStdString());
        int v = graph.vertex(b.toStdString());
        if (add) graph.addEdge(u, v, weight->value());
        else graph.removeEdge(u, v);
        refresh();
    }

    void sample() {
        graph.clear();
        const char* names[] = { "A", "B", "C", "D", "E", "F" };
        for (const char* n : names) graph.vertex(n);
        const int edges[][3] = { { 0,1,4 },{ 0,2,2 },{ 2,1,1 },{ 1,3,5 },{ 2,3,8 },
                                { 2,4,10 },{ 3,4,2 },{ 3,5,6 },{ 4,5,3 } };
        for (const auto& e : edges) graph.addEdge(e[0], e[1], e[2]);
        refresh();
    }

    // run Dijkstra once, then replay the recorded steps one by one
    void prepare() {
        timer->stop();
        if (graph.size() == 0 || source->currentIndex() < 0) return;
        res = dijkstra(graph, source->currentIndex());
        view->reset();
        view->dist[source->currentIndex()] = 0;
        idx = 0;
        active = true;
        output->clear();
        output->appendPlainText("Start at " + label(source->currentIndex()) + ", d=0");
    }

    void togglePause() {
        if (!active) return;
        if (timer->isActive()) { timer->stop(); pauseBtn->setText("Resume"); }
        else { timer->start(delay->value()); pauseBtn->setText("Pause"); }
    }

    void step() {
        if (!active) return;
        if (idx >= res.steps.size()) { finish(); return; }
        const Step& st = res.steps[idx++];
        if (st.isVisit) {
            view->current = st.u;
            view->visited[st.u] = 1;
            view->edgeA = view->edgeB = -1;
            output->appendPlainText("Pick " + label(st.u) + " (smallest distance = " + QString::number(st.dist) + ")");
        }
        else {
            view->edgeA = st.u;
            view->edgeB = st.v;
            view->dist[st.v] = st.dist;
            output->appendPlainText("  Relax " + label(st.u) + " -> " + label(st.v) +
                ": new distance " + QString::number(st.dist));
        }
        view->update();
    }

    void finish() {
        timer->stop();
        active = false;
        pauseBtn->setText("Pause");
        int t = target->currentIndex();
        view->current = view->edgeA = view->edgeB = -1;
        view->path = res.pathTo(t);
        view->update();
        QStringList route;
        for (int v : view->path) route << label(v);
        QString msg;
        if (route.isEmpty())
            msg = QString("\nNo path to destination.");
        else
            msg = QString("\nShortest path: ") + route.join(" -> ") + QString("\nCost: ") + QString::number(res.dist[t]);
        output->appendPlainText(msg);
    }

public:
    MainWindow() {
        setWindowTitle("Dijkstra Animation - Linked List + Priority Queue");
        weight->setRange(0, 100000);
        weight->setValue(1);
        delay->setRange(100, 1500);
        delay->setValue(700);
        output->setReadOnly(true);

        auto* form = new QFormLayout;
        form->addRow("From:", from);
        form->addRow("To:", to);
        form->addRow("Weight:", weight);
        auto* side = new QVBoxLayout;
        side->addLayout(form);
        auto button = [this, side](const QString& text, std::function<void()> action) {
            QPushButton* b = new QPushButton(text);
            side->addWidget(b);
            connect(b, &QPushButton::clicked, this, action);
            return b;
            };
        button("Add / update edge", [this] { editEdge(true); });
        button("Remove edge", [this] { editEdge(false); });
        auto* route = new QFormLayout;
        route->addRow("Source:", source);
        route->addRow("Destination:", target);
        route->addRow("Delay (ms):", delay);
        side->addLayout(route);
        button("Start animation", [this] { prepare(); timer->start(delay->value()); pauseBtn->setText("Pause"); });
        pauseBtn = button("Pause", [this] { togglePause(); });
        button("Next step", [this] { timer->stop(); if (!active) prepare(); step(); pauseBtn->setText("Resume"); });
        button("Load sample graph", [this] { sample(); });
        button("Clear", [this] { graph.clear(); refresh(); });
        side->addWidget(output);

        connect(timer, &QTimer::timeout, this, [this] { step(); });
        connect(delay, &QSlider::valueChanged, this, [this](int v) { timer->setInterval(v); });

        auto* layout = new QHBoxLayout(this);
        layout->addLayout(side, 1);
        layout->addWidget(view, 2);
        sample();
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.resize(980, 600);
    window.show();
    return app.exec();
}