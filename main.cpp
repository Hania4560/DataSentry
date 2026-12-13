#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QFrame>
#include <QTimer>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QVector>
#include <QString>
#include <QStringList>
#include <functional>
#include <algorithm>
#include <numeric>
#include <cmath>

static const double PI = 3.14159265358979323846;

// ===================== DSA PART (all custom-built) =====================

// 1) HASH MAP (separate chaining): feature name -> statistics
template <class V> class HashMap {
    struct Node { QString key; V val; Node *next; };
    QVector<Node*> b;
    int n = 0;
    static unsigned hashStr(const QString &s) {
        unsigned h = 5381;
        for (int i = 0; i < s.size(); i++) h = h * 33u + s[i].unicode();
        return h;
    }
    void rehash() {
        QVector<Node*> nb; nb.fill(nullptr, b.size() * 2);
        for (int i = 0; i < b.size(); i++) {
            Node *c = b[i];
            while (c) {
                Node *nx = c->next;
                unsigned k = hashStr(c->key) % nb.size();
                c->next = nb[k]; nb[k] = c; c = nx;
            }
        }
        b = nb;
    }
public:
    HashMap() { b.fill(nullptr, 16); }
    HashMap(const HashMap &) = delete;
    HashMap &operator=(const HashMap &) = delete;
    V &operator[](const QString &key) {
        unsigned k = hashStr(key) % b.size();
        for (Node *c = b[k]; c; c = c->next) if (c->key == key) return c->val;
        if (n + 1 > b.size() * 3 / 4) { rehash(); k = hashStr(key) % b.size(); }
        b[k] = new Node{key, V(), b[k]};
        n++;
        return b[k]->val;
    }
    V *find(const QString &key) {
        unsigned k = hashStr(key) % b.size();
        for (Node *c = b[k]; c; c = c->next) if (c->key == key) return &c->val;
        return nullptr;
    }
    void clear() {
        for (int i = 0; i < b.size(); i++) {
            Node *c = b[i];
            while (c) { Node *t = c; c = c->next; delete t; }
            b[i] = nullptr;
        }
        n = 0;
    }
    ~HashMap() { clear(); }
};

// 2) BINARY SEARCH TREE with subtree sizes: ordered values, rank + percentiles
class BST {
    struct Node {
        double key; int size = 1; Node *l = nullptr, *r = nullptr;
        Node(double k) : key(k) {}
    };
    Node *root = nullptr;
public:
    BST() {}
    BST(const BST &) = delete;
    BST &operator=(const BST &) = delete;
    void insert(double v) {
        Node *nn = new Node(v);
        if (!root) { root = nn; return; }
        Node *c = root;
        while (true) {
            c->size++;
            if (v < c->key) { if (!c->l) { c->l = nn; return; } c = c->l; }
            else            { if (!c->r) { c->r = nn; return; } c = c->r; }
        }
    }
    int size() const { return root ? root->size : 0; }
    int rank(double v) const {                  // how many stored values are < v
        int r = 0; Node *c = root;
        while (c) {
            if (v <= c->key) c = c->l;
            else { r += 1 + (c->l ? c->l->size : 0); c = c->r; }
        }
        return r;
    }
    double kth(int k) const {                   // k-th smallest (0-based)
        Node *c = root;
        while (c) {
            int ls = c->l ? c->l->size : 0;
            if (k < ls) c = c->l;
            else if (k == ls) return c->key;
            else { k -= ls + 1; c = c->r; }
        }
        return 0;
    }
    double percentile(double p) const {
        int n = size(); if (!n) return 0;
        return kth(int(std::lround(p * (n - 1))));
    }
    ~BST() {
        QVector<Node*> st;
        if (root) st.append(root);
        while (!st.isEmpty()) {
            Node *c = st.takeLast();
            if (c->l) st.append(c->l);
            if (c->r) st.append(c->r);
            delete c;
        }
    }
};

struct Anom {
    int idx = 0, feat = 0;
    double score = 0, value = 0, mean = 0, std = 0;
};

// 3) MIN-HEAP of size K -> keeps the K most anomalous records
class MinHeap {
    QVector<Anom> a;
    void up(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (a[p].score <= a[i].score) break;
            std::swap(a[p], a[i]); i = p;
        }
    }
    void down(int i) {
        int n = a.size();
        while (true) {
            int l = 2 * i + 1, r = l + 1, m = i;
            if (l < n && a[l].score < a[m].score) m = l;
            if (r < n && a[r].score < a[m].score) m = r;
            if (m == i) break;
            std::swap(a[m], a[i]); i = m;
        }
    }
    Anom popMin() {
        Anom top = a[0];
        a[0] = a.last(); a.removeLast();
        if (!a.isEmpty()) down(0);
        return top;
    }
public:
    int cap = 10;
    void clear() { a.clear(); }
    int size() const { return a.size(); }
    void push(const Anom &x) {
        if (a.size() < cap) { a.append(x); up(a.size() - 1); }
        else if (x.score > a[0].score) { a[0] = x; down(0); }
    }
    QVector<Anom> sortedDesc() const {          // heap-sort a copy
        MinHeap tmp; tmp.a = a; tmp.cap = cap;
        QVector<Anom> out;
        while (tmp.size() > 0) out.prepend(tmp.popMin());
        return out;
    }
};

// 4) SLIDING WINDOW: circular queue with running sum / sum of squares
class SlideWindow {
    QVector<double> buf;
    int head = 0, cnt = 0, cap = 30;
    double sum = 0, sq = 0;
public:
    void init(int c) { cap = c; buf.fill(0.0, c); head = 0; cnt = 0; sum = 0; sq = 0; }
    void push(double v) {
        if (cnt == cap) {
            double old = buf[head];
            sum -= old; sq -= old * old;
            buf[head] = v; head = (head + 1) % cap;
        } else { buf[(head + cnt) % cap] = v; cnt++; }
        sum += v; sq += v * v;
    }
    int count() const { return cnt; }
    double mean() const { return cnt ? sum / cnt : 0; }
    double stddev() const {
        if (!cnt) return 0;
        double m = sum / cnt, var = sq / cnt - m * m;
        return var > 0 ? std::sqrt(var) : 0;
    }
};

// queue (used by the graph BFS)
template <class T> class Queue {
    struct Node { T v; Node *next; };
    Node *front = nullptr, *rear = nullptr;
public:
    void enqueue(const T &v) {
        Node *nd = new Node{v, nullptr};
        if (!rear) front = rear = nd; else { rear->next = nd; rear = nd; }
    }
    bool dequeue(T &out) {
        if (!front) return false;
        Node *t = front; out = t->v; front = front->next;
        if (!front) rear = nullptr;
        delete t; return true;
    }
    bool empty() const { return front == nullptr; }
    ~Queue() { T tmp; while (dequeue(tmp)) {} }
};

// 5) GRAPH (adjacency lists): relationships between anomalous records
class Graph {
    struct Edge { int to; Edge *next; };
    QVector<Edge*> adj;
public:
    Graph() {}
    Graph(const Graph &) = delete;
    Graph &operator=(const Graph &) = delete;
    void clear() {
        for (int i = 0; i < adj.size(); i++) {
            Edge *e = adj[i];
            while (e) { Edge *t = e; e = e->next; delete t; }
        }
        adj.clear();
    }
    void addNode() { adj.append(nullptr); }
    void addEdge(int a, int b) {
        adj[a] = new Edge{b, adj[a]};
        adj[b] = new Edge{a, adj[b]};
    }
    int size() const { return adj.size(); }
    QVector<int> neighbors(int a) const {
        QVector<int> v;
        for (Edge *e = adj[a]; e; e = e->next) v.append(e->to);
        return v;
    }
    QVector<int> components(int &count) const {        // BFS with a queue
        QVector<int> comp(adj.size(), -1);
        count = 0;
        for (int s = 0; s < adj.size(); s++) {
            if (comp[s] != -1) continue;
            Queue<int> q; q.enqueue(s); comp[s] = count;
            while (!q.empty()) {
                int u; q.dequeue(u);
                for (Edge *e = adj[u]; e; e = e->next)
                    if (comp[e->to] == -1) { comp[e->to] = count; q.enqueue(e->to); }
            }
            count++;
        }
        return comp;
    }
    ~Graph() { clear(); }
};

// ===================== ENGINE =====================
struct FeatureStats { int n = 0; double mean = 0, std = 0, mn = 0, mx = 0, median = 0, p5 = 0, p95 = 0; };

class Engine {
public:
    QStringList names;
    QVector<QVector<double>> data;
    int n = 0;
    HashMap<FeatureStats> stats;
    QVector<BST*> bsts;
    int win = 30;
    double thresh = 3.0;

    QVector<QVector<double>> wMean, wDen, zs;
    QVector<double> recScore;
    QVector<int> recFeat, nodeOfRecord, perFeature;
    QVector<SlideWindow> windows;
    MinHeap heap;
    QVector<Anom> anomalies;
    Graph graph;
    QVector<int> comp;
    int compCount = 0, processed = 0, version = 0;
    bool compDirty = true;

    Engine() { heap.cap = 10; }
    ~Engine() { clearTrees(); }
    void clearTrees() { for (BST *b : bsts) delete b; bsts.clear(); }

    void load(const QStringList &nm, const QVector<QVector<double>> &d) {
        clearTrees(); stats.clear();
        names = nm; data = d; n = d.isEmpty() ? 0 : d[0].size();
        QRandomGenerator rng(12345);
        for (int f = 0; f < names.size(); f++) {
            QVector<int> order(n);
            std::iota(order.begin(), order.end(), 0);
            for (int i = n - 1; i > 0; i--) std::swap(order[i], order[int(rng.bounded(i + 1))]);   // shuffle => balanced BST
            BST *t = new BST;
            double sum = 0, sq = 0, mn = 1e300, mx = -1e300;
            for (int k = 0; k < n; k++) {
                double v = data[f][order[k]];
                t->insert(v);
                sum += v; sq += v * v; mn = std::min(mn, v); mx = std::max(mx, v);
            }
            bsts.append(t);
            FeatureStats &s = stats[names[f]];
            s.n = n; s.mean = sum / n;
            double var = sq / n - s.mean * s.mean;
            s.std = var > 0 ? std::sqrt(var) : 0;
            s.mn = mn; s.mx = mx;
            s.median = t->percentile(0.5); s.p5 = t->percentile(0.05); s.p95 = t->percentile(0.95);
        }
        resetRun();
    }

    void resetRun() {
        int F = names.size();
        wMean = QVector<QVector<double>>(F, QVector<double>(n, 0.0));
        wDen = wMean; zs = wMean;
        recScore.fill(0.0, n); recFeat.fill(0, n); nodeOfRecord.fill(-1, n);
        perFeature.fill(0, F);
        windows.clear();
        for (int f = 0; f < F; f++) { SlideWindow w; w.init(win); windows.append(w); }
        heap.clear(); anomalies.clear(); graph.clear();
        comp.clear(); compCount = 0; compDirty = true;
        processed = 0; version++;
    }

    void step() {                               // scan ONE record
        if (processed >= n) return;
        int i = processed, F = names.size();
        double best = 0; int bf = 0;
        for (int f = 0; f < F; f++) {
            SlideWindow &w = windows[f];
            double v = data[f][i], m = v, den = 0, z = 0;
            if (w.count() >= 8) {
                m = w.mean();
                den = std::max(w.stddev(), 0.02 * stats.find(names[f])->std + 1e-9);
                z = (v - m) / den;
            }
            wMean[f][i] = m; wDen[f][i] = den; zs[f][i] = z;
            if (std::fabs(z) > best) { best = std::fabs(z); bf = f; }
            w.push(v);
        }
        recScore[i] = best; recFeat[i] = bf;
        if (best >= thresh) {
            Anom a; a.idx = i; a.feat = bf; a.score = best;
            a.value = data[bf][i]; a.mean = wMean[bf][i]; a.std = wDen[bf][i];
            heap.push(a);
            anomalies.append(a);
            perFeature[bf]++;
            int node = anomalies.size() - 1;
            nodeOfRecord[i] = node;
            graph.addNode();
            for (int j = node - 1; j >= 0; j--) {          // link nearby / same-feature anomalies
                int d = a.idx - anomalies[j].idx;
                if (d > 25) break;
                if (d <= 5 || anomalies[j].feat == a.feat) graph.addEdge(j, node);
            }
            version++; compDirty = true;
        }
        processed++;
    }

    void updateComponents() { comp = graph.components(compCount); compDirty = false; }
};

// ===================== DATA LOADING =====================
static void makeSample(QStringList &names, QVector<QVector<double>> &d, int seed) {
    QRandomGenerator rng(seed);
    auto gauss = [&]() {
        double u1 = rng.generateDouble() + 1e-12, u2 = rng.generateDouble();
        return std::sqrt(-2.0 * std::log(u1)) * std::cos(2 * PI * u2);
    };
    const int N = 420;
    names = QStringList() << "Temperature" << "Pressure" << "Vibration" << "Power Usage" << "Latency";
    d = QVector<QVector<double>>(5, QVector<double>(N, 0.0));
    for (int i = 0; i < N; i++) {
        double t = i;
        d[0][i] = 60 + 6 * std::sin(t / 40.0) + gauss() * 0.8;
        d[1][i] = 101 + 2 * std::sin(t / 55.0 + 1) + gauss() * 0.5;
        d[2][i] = 2.0 + 0.3 * std::sin(t / 25.0) + gauss() * 0.15;
        d[3][i] = 500 + 40 * std::sin(t / 30.0) + gauss() * 8;
        d[4][i] = 35 + gauss() * 3;
    }
    const double sc[5] = {3.0, 1.5, 0.6, 30, 9};
    for (int k = 0; k < 9; k++) {                             // random spikes
        int idx = 40 + int(rng.bounded(N - 50)), f = int(rng.bounded(5));
        d[f][idx] += (rng.bounded(2) ? 1 : -1) * sc[f] * (2.2 + 1.2 * rng.generateDouble());
    }
    for (int i = 250; i <= 254; i++) {                        // a burst (related anomalies)
        d[2][i] += 1.8 + 0.8 * rng.generateDouble();
        d[3][i] += 120 + 40 * rng.generateDouble();
    }
    for (int i = 330; i < N; i++) d[0][i] += 14;              // sudden level shift
}

static bool loadCsv(const QString &path, QStringList &names, QVector<QVector<double>> &data, QString &err) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { err = "Could not open the file."; return false; }
    QTextStream ts(&f);
    QStringList lines;
    while (!ts.atEnd()) { QString l = ts.readLine(); if (!l.trimmed().isEmpty()) lines << l; }
    if (lines.size() < 21) { err = "The file needs at least 20 data rows."; return false; }
    QChar sep = ',';
    int bc = lines[0].count(','), sc = lines[0].count(';'), tc = lines[0].count('\t');
    if (sc > bc && sc >= tc) sep = ';'; else if (tc > bc && tc > sc) sep = '\t';
    QVector<QStringList> rows;
    for (const QString &l : lines) rows.append(l.split(sep));
    auto isNum = [](const QString &s) { bool ok = false; s.trimmed().toDouble(&ok); return ok; };
    bool header = false;
    for (const QString &c : rows[0]) if (!c.trimmed().isEmpty() && !isNum(c)) header = true;
    int start = header ? 1 : 0, cols = rows[0].size();
    int R = std::min(static_cast<int>(rows.size()) - start, 6000);
    static const QStringList skip = {"id", "index", "time", "timestamp", "date", "row", "no", "sr"};
    for (int c = 0; c < cols && names.size() < 8; c++) {
        QString nm = (header && c < rows[0].size() && !rows[0][c].trimmed().isEmpty())
        ? rows[0][c].trimmed() : QString("Feature %1").arg(c + 1);
        if (skip.contains(nm.toLower())) continue;
        int good = 0;
        for (int r = 0; r < R; r++) if (c < rows[start + r].size() && isNum(rows[start + r][c])) good++;
        if (good < 0.9 * R) continue;
        QVector<double> col; col.reserve(R);
        double last = 0;
        for (int r = 0; r < R; r++) {
            if (c < rows[start + r].size() && isNum(rows[start + r][c])) last = rows[start + r][c].trimmed().toDouble();
            col.append(last);
        }
        names << nm; data.append(col);
    }
    if (names.isEmpty()) { err = "No numeric columns found in the file."; return false; }
    return true;
}

// ===================== CUSTOM WIDGETS =====================
static QString nf(double v, int dec = 2) { return QString::number(v, 'f', dec); }

// ---- main chart: series + sliding-window band + anomaly dots ----
class ChartWidget : public QWidget {
public:
    Engine *e; int feat = 0, sel = -1;
    std::function<void(int)> onPick;
    ChartWidget(Engine *eng) : e(eng) { setMinimumSize(420, 260); }
protected:
    QRectF plot() const { return QRectF(54, 10, width() - 54 - 14, height() - 10 - 28); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (e->n == 0 || feat < 0 || feat >= e->names.size()) {
            p.setPen(QColor("#6f7ba6")); p.drawText(rect(), Qt::AlignCenter, "Load a dataset to begin"); return;
        }
        QRectF pr = plot();
        int n = e->n, m = std::max(1, e->processed);
        const QVector<double> &v = e->data[feat];
        FeatureStats *st = e->stats.find(e->names[feat]);
        double range = st->mx - st->mn; if (range <= 0) range = 1;
        double lo = st->mn - 0.12 * range, hi = st->mx + 0.12 * range;
        auto X = [&](double i) { return pr.left() + (n > 1 ? i / (n - 1) : 0.5) * pr.width(); };
        auto Y = [&](double val) { return pr.bottom() - (val - lo) / (hi - lo) * pr.height(); };

        QFont f = p.font(); f.setPointSize(8); p.setFont(f);
        for (int k = 0; k <= 4; k++) {
            double y = pr.top() + k * pr.height() / 4.0;
            p.setPen(QPen(QColor("#1b2547"), 1)); p.drawLine(QPointF(pr.left(), y), QPointF(pr.right(), y));
            p.setPen(QColor("#6f7ba6"));
            p.drawText(QRectF(0, y - 8, pr.left() - 6, 16), Qt::AlignRight | Qt::AlignVCenter, nf(hi - k * (hi - lo) / 4.0, range < 10 ? 2 : 1));
        }
        for (int k = 0; k <= 5; k++) {
            int idx = int(std::lround(k * (n - 1) / 5.0));
            p.setPen(QColor("#6f7ba6"));
            p.drawText(QRectF(X(idx) - 24, pr.bottom() + 6, 48, 16), Qt::AlignCenter, QString::number(idx));
        }
        p.setClipRect(pr.adjusted(-2, -3, 2, 3));

        if (e->processed < n) {                                      // not yet scanned part (dim)
            QPainterPath ghost; ghost.moveTo(X(0), Y(v[0]));
            for (int i = 1; i < n; i++) ghost.lineTo(X(i), Y(v[i]));
            p.setBrush(Qt::NoBrush); p.setPen(QPen(QColor("#25325c"), 1.2)); p.drawPath(ghost);
        }
        // expected band (mean +- T * std of the sliding window)
        int first = -1;
        for (int i = 0; i < m; i++) if (e->wDen[feat][i] > 0) { first = i; break; }
        if (first >= 0) {
            QPainterPath band;
            for (int i = first; i < m; i++) {
                double y = Y(e->wMean[feat][i] + e->thresh * e->wDen[feat][i]);
                if (i == first) band.moveTo(X(i), y); else band.lineTo(X(i), y);
            }
            for (int i = m - 1; i >= first; i--) band.lineTo(X(i), Y(e->wMean[feat][i] - e->thresh * e->wDen[feat][i]));
            band.closeSubpath();
            p.setPen(Qt::NoPen); p.setBrush(QColor(0, 229, 255, 26)); p.drawPath(band);
        }
        // line + area
        QPainterPath line; line.moveTo(X(0), Y(v[0]));
        for (int i = 1; i < m; i++) line.lineTo(X(i), Y(v[i]));
        QPainterPath area = line;
        area.lineTo(X(m - 1), pr.bottom()); area.lineTo(X(0), pr.bottom()); area.closeSubpath();
        QLinearGradient g(0, pr.top(), 0, pr.bottom());
        g.setColorAt(0, QColor(100, 120, 255, 95)); g.setColorAt(1, QColor(100, 120, 255, 4));
        p.setPen(Qt::NoPen); p.setBrush(g); p.drawPath(area);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(79, 140, 255, 70), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(line);
        p.setPen(QPen(QColor("#7fb0ff"), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(line);

        // replay: sliding window + scan cursor
        if (e->processed < n && e->processed > 0) {
            double x0 = X(std::max(0, m - 1 - e->win)), x1 = X(m - 1);
            p.setPen(QPen(QColor(167, 139, 250, 150), 1)); p.setBrush(QColor(167, 139, 250, 38));
            p.drawRect(QRectF(x0, pr.top(), x1 - x0, pr.height()));
            p.setPen(QPen(QColor("#ffd600"), 1.5, Qt::DashLine)); p.drawLine(QPointF(x1, pr.top()), QPointF(x1, pr.bottom()));
        }
        // anomaly dots
        for (int i = 0; i < m; i++) {
            if (std::fabs(e->zs[feat][i]) < e->thresh) continue;
            QPointF c(X(i), Y(v[i]));
            p.setPen(Qt::NoPen); p.setBrush(QColor(255, 59, 78, 70)); p.drawEllipse(c, 10, 10);
            p.setPen(QPen(QColor("#ffffff"), 1)); p.setBrush(QColor("#ff3b4e")); p.drawEllipse(c, 4.5, 4.5);
        }
        if (sel >= 0 && sel < m) {
            QPointF c(X(sel), Y(v[sel]));
            p.setBrush(Qt::NoBrush); p.setPen(QPen(QColor("#ffd600"), 2)); p.drawEllipse(c, 12, 12);
            p.setPen(QPen(QColor(255, 214, 0, 90), 1, Qt::DotLine)); p.drawLine(QPointF(c.x(), pr.top()), QPointF(c.x(), pr.bottom()));
        }
        p.setClipping(false);
        p.setPen(QColor("#6f7ba6")); p.setBrush(Qt::NoBrush);
        p.drawText(QRectF(pr.left() + 6, pr.top() + 2, 300, 14), Qt::AlignLeft, "shaded band = expected range (mean ± threshold × σ of the sliding window)");
    }
    void mousePressEvent(QMouseEvent *ev) override {
        if (e->n == 0 || !onPick) return;
        QRectF pr = plot();
        int idx = int(std::lround((ev->pos().x() - pr.left()) / pr.width() * (e->n - 1)));
        int bestI = -1, bestD = 9999;
        for (int i = std::max(0, idx - 7); i <= std::min(e->processed - 1, idx + 7); i++)
            if (std::fabs(e->zs[feat][i]) >= e->thresh && std::abs(i - idx) < bestD) { bestD = std::abs(i - idx); bestI = i; }
        if (bestI >= 0) onPick(bestI);
    }
};

// ---- red bars: anomalies per feature ----
class BarWidget : public QWidget {
public:
    Engine *e;
    BarWidget(Engine *eng) : e(eng) { setMinimumSize(240, 150); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        int F = e->names.size();
        if (F == 0 || e->perFeature.size() != F) return;
        int mx = 1; for (int c : e->perFeature) mx = std::max(mx, c);
        QRectF pr(8, 20, width() - 16, height() - 44);
        double slot = pr.width() / F, bw = std::min(40.0, slot * 0.55);
        QFont f = p.font(); f.setPointSize(8); p.setFont(f);
        for (int k = 0; k < F; k++) {
            double h = pr.height() * e->perFeature[k] / mx;
            QRectF r(pr.left() + k * slot + (slot - bw) / 2, pr.bottom() - h, bw, h);
            QLinearGradient g(0, r.top(), 0, r.bottom());
            g.setColorAt(0, QColor("#ff5c6c")); g.setColorAt(1, QColor("#a3122a"));
            p.setPen(Qt::NoPen); p.setBrush(g); p.drawRoundedRect(r, 4, 4);
            p.setPen(QColor("#ffffff"));
            p.drawText(QRectF(r.left() - 10, r.top() - 17, bw + 20, 15), Qt::AlignCenter, QString::number(e->perFeature[k]));
            p.setPen(QColor("#8fa0d6"));
            QString nm = e->names[k]; if (nm.size() > 9) nm = nm.left(8) + ".";
            p.drawText(QRectF(pr.left() + k * slot, pr.bottom() + 4, slot, 16), Qt::AlignCenter, nm);
        }
    }
};

// ---- histogram of anomaly scores ----
class HistWidget : public QWidget {
public:
    Engine *e;
    HistWidget(Engine *eng) : e(eng) { setMinimumSize(240, 130); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        int m = e->processed;
        if (m == 0) { p.setPen(QColor("#6f7ba6")); p.drawText(rect(), Qt::AlignCenter, "waiting for data..."); return; }
        const int B = 16;
        double mx = std::max(e->thresh + 2.0, 6.0);
        QVector<int> cnt(B, 0); int cmax = 1;
        for (int i = 0; i < m; i++) {
            double s = std::min(e->recScore[i], mx - 1e-9);
            int b = std::min(B - 1, int(s / mx * B));
            cmax = std::max(cmax, ++cnt[b]);
        }
        QRectF pr(8, 10, width() - 16, height() - 34);
        double bw = pr.width() / B;
        for (int b = 0; b < B; b++) {
            double h = pr.height() * std::log(1.0 + cnt[b]) / std::log(1.0 + cmax);
            QRectF r(pr.left() + b * bw + 1.5, pr.bottom() - h, bw - 3, h);
            bool bad = (b * mx / B) >= e->thresh - mx / B * 0.5;
            QLinearGradient g(0, r.top(), 0, r.bottom());
            if (bad) { g.setColorAt(0, QColor("#ff8a50")); g.setColorAt(1, QColor("#ff3b4e")); }
            else     { g.setColorAt(0, QColor("#5b8cff")); g.setColorAt(1, QColor("#2a3a8f")); }
            p.setPen(Qt::NoPen); p.setBrush(g); p.drawRoundedRect(r, 2, 2);
        }
        double tx = pr.left() + e->thresh / mx * pr.width();
        p.setPen(QPen(QColor("#ffd600"), 1.5, Qt::DashLine)); p.drawLine(QPointF(tx, pr.top()), QPointF(tx, pr.bottom()));
        QFont f = p.font(); f.setPointSize(8); p.setFont(f);
        p.setPen(QColor("#8fa0d6"));
        p.drawText(QRectF(pr.left(), pr.bottom() + 4, 80, 14), Qt::AlignLeft, "0 σ");
        p.drawText(QRectF(pr.center().x() - 70, pr.bottom() + 4, 140, 14), Qt::AlignCenter, "score (log count)");
        p.drawText(QRectF(pr.right() - 60, pr.bottom() + 4, 60, 14), Qt::AlignRight, nf(mx, 0) + " σ");
    }
};

// ---- graph of related anomalies ----
class GraphWidget : public QWidget {
    struct Hit { QPointF pos; int rec; };
    QVector<Hit> hits;
public:
    Engine *e; int sel = -1;
    std::function<void(int)> onPick;
    GraphWidget(Engine *eng) : e(eng) { setMinimumSize(300, 170); }
protected:
    QColor compColor(int node, int alpha) const {
        if (e->comp.size() != e->anomalies.size()) return QColor(0, 229, 255, alpha);
        QColor c = QColor::fromHsv((e->comp[node] * 67) % 360, 190, 255); c.setAlpha(alpha); return c;
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        hits.clear();
        int A = e->anomalies.size();
        if (A == 0) { p.setPen(QColor("#6f7ba6")); p.drawText(rect(), Qt::AlignCenter, "No anomalies found yet"); return; }
        QVector<int> order(A);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b) { return e->anomalies[a].score > e->anomalies[b].score; });
        int m = std::min(A, 36); order.resize(m);
        std::sort(order.begin(), order.end());
        QVector<int> posOf(A, -1);
        QPointF c(width() / 2.0, height() / 2.0 + 6);
        double R = std::min(width(), height()) / 2.0 - 28;
        QVector<QPointF> pts(m);
        for (int k = 0; k < m; k++) {
            double ang = -PI / 2 + 2 * PI * k / m;
            pts[k] = QPointF(c.x() + R * std::cos(ang), c.y() + R * std::sin(ang));
            posOf[order[k]] = k;
        }
        for (int k = 0; k < m; k++) {
            int u = order[k];
            for (int v : e->graph.neighbors(u)) {
                int k2 = posOf[v];
                if (k2 > k) { p.setPen(QPen(compColor(u, 120), 1.4)); p.drawLine(pts[k], pts[k2]); }
            }
        }
        QFont f = p.font(); f.setPointSize(7); p.setFont(f);
        for (int k = 0; k < m; k++) {
            int u = order[k]; const Anom &a = e->anomalies[u];
            double r = 4 + std::min(a.score, 8.0) * 0.6;
            p.setPen(Qt::NoPen); p.setBrush(compColor(u, 60)); p.drawEllipse(pts[k], r + 5, r + 5);
            p.setBrush(compColor(u, 255)); p.drawEllipse(pts[k], r, r);
            if (a.idx == sel) { p.setBrush(Qt::NoBrush); p.setPen(QPen(Qt::white, 2)); p.drawEllipse(pts[k], r + 4, r + 4); }
            if (m <= 24) {
                p.setPen(QColor("#8fa0d6"));
                QPointF d = pts[k] - c; double L = std::sqrt(d.x() * d.x() + d.y() * d.y()) + 1e-9;
                QPointF q = pts[k] + QPointF(d.x() / L * 16, d.y() / L * 12);
                p.drawText(QRectF(q.x() - 18, q.y() - 7, 36, 14), Qt::AlignCenter, "#" + QString::number(a.idx));
            }
            hits.append({pts[k], a.idx});
        }
        int links = 0;
        for (int u = 0; u < A; u++) links += e->graph.neighbors(u).size();
        p.setPen(QColor("#8fa0d6")); p.setFont(QFont(font().family(), 8));
        p.drawText(QRectF(6, 4, width() - 12, 16), Qt::AlignLeft,
                   QString("%1 anomalies · %2 links · %3 incident(s)%4").arg(A).arg(links / 2).arg(e->compCount)
                       .arg(A > m ? QString(" · showing top %1").arg(m) : QString()));
    }
    void mousePressEvent(QMouseEvent *ev) override {
        if (!onPick) return;
        int best = -1; double bd = 14;
        for (const Hit &h : hits) {
            double dx = h.pos.x() - ev->pos().x(), dy = h.pos.y() - ev->pos().y();
            double d = std::sqrt(dx * dx + dy * dy);
            if (d < bd) { bd = d; best = h.rec; }
        }
        if (best >= 0) onPick(best);
    }
};

// ===================== MAIN WINDOW =====================
static QFrame *makePanel(const QString &title, QWidget *inner) {
    QFrame *f = new QFrame(); f->setObjectName("panel");
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 10, 12, 10); l->setSpacing(6);
    QLabel *t = new QLabel(title); t->setObjectName("ptitle");
    l->addWidget(t); l->addWidget(inner, 1);
    return f;
}

class DashWindow : public QWidget {
    Engine e;
    ChartWidget *chart; BarWidget *bars; HistWidget *hist; GraphWidget *graphW;
    QTableWidget *topTable, *statTable;
    QLabel *kpi[5], *logLbl, *whyLbl, *thrLbl, *speedLbl;
    QComboBox *featBox;
    QSlider *thrSlider, *speedSlider;
    QSpinBox *winSpin;
    QPushButton *btnReplay;
    QTimer timer;
    int sel = -1, lastVersion = -1, sampleCounter = 0;
    bool replaying = false, selDirty = true;

public:
    DashWindow() {
        setObjectName("root");
        setAttribute(Qt::WA_StyledBackground, true);
        setWindowTitle("DataSentry - Intelligent Data Anomaly Detection Engine");
        resize(1400, 860);
        setStyleSheet(
            "QWidget{color:#e6ebff;font-family:'Segoe UI';font-size:13px;}"
            "QWidget#root{background:#0a0e1a;}"
            "QFrame#panel{background:#101730;border:1px solid #1d2850;border-radius:14px;}"
            "QLabel{background:transparent;}"
            "QLabel#ptitle{color:#9fb0e6;font-weight:bold;font-size:11px;letter-spacing:1px;}"
            "QFrame#side{background:#0d1328;border:1px solid #1d2850;border-radius:16px;}"
            "QPushButton#side{background:transparent;border:none;border-radius:12px;color:#8fa0d6;padding:9px 2px;font-size:11px;}"
            "QPushButton#side:hover{background:#1a2347;color:#ffffff;}"
            "QLabel#kpi{background:#101730;border:1px solid #1d2850;border-radius:12px;padding:6px;}"
            "QComboBox,QSpinBox{background:#131c3a;border:1px solid #2a376a;border-radius:8px;padding:5px;}"
            "QComboBox QAbstractItemView{background:#131c3a;selection-background-color:#4f8cff;}"
            "QSlider::groove:horizontal{height:4px;background:#1d2850;border-radius:2px;}"
            "QSlider::sub-page:horizontal{background:#4f8cff;border-radius:2px;}"
            "QSlider::handle:horizontal{background:#7fb0ff;width:14px;margin:-6px 0;border-radius:7px;}"
            "QTableWidget{background:transparent;border:none;gridline-color:#1d2850;}"
            "QHeaderView::section{background:#0d1428;color:#8fa0d6;border:none;padding:5px;}"
            "QTableWidget::item:selected{background:#22305f;color:#ffffff;}"
            "QToolTip{background:#131c3a;color:#e6ebff;border:1px solid #4f8cff;}");

        QHBoxLayout *root = new QHBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12); root->setSpacing(12);

        // ---------- sidebar ----------
        QFrame *side = new QFrame(); side->setObjectName("side"); side->setFixedWidth(74);
        QVBoxLayout *sv = new QVBoxLayout(side);
        sv->setContentsMargins(6, 10, 6, 10); sv->setSpacing(4);
        QLabel *logo = new QLabel("DS"); logo->setAlignment(Qt::AlignCenter); logo->setFixedSize(44, 44);
        logo->setStyleSheet("background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #4f8cff,stop:1 #a78bfa);"
                            "border-radius:14px;font-weight:bold;font-size:16px;color:white;");
        sv->addWidget(logo, 0, Qt::AlignHCenter);
        sv->addSpacing(10);
        auto sideBtn = [&](const QString &txt, const QString &tip) {
            QPushButton *b = new QPushButton(txt); b->setObjectName("side"); b->setToolTip(tip);
            b->setFocusPolicy(Qt::NoFocus); sv->addWidget(b); return b;
        };
        QPushButton *bOpen = sideBtn("📂\nOpen CSV", "Upload your own dataset");
        QPushButton *bSample = sideBtn("✨\nSample", "Generate demo data with hidden anomalies");
        btnReplay = sideBtn("▶\nReplay", "Watch the algorithm discover anomalies step by step");
        QPushButton *bStep = sideBtn("⏭\nStep", "Scan one record");
        QPushButton *bAll = sideBtn("⏩\nShow all", "Finish the scan instantly");
        sv->addStretch();
        QPushButton *bHelp = sideBtn("❓\nHelp", "How it works");
        root->addWidget(side);

        // ---------- main column ----------
        QVBoxLayout *mainCol = new QVBoxLayout();
        mainCol->setSpacing(10);
        root->addLayout(mainCol, 1);

        // header
        QHBoxLayout *head = new QHBoxLayout();
        QVBoxLayout *tcol = new QVBoxLayout(); tcol->setSpacing(0);
        QLabel *title = new QLabel("Anomaly Detection");
        title->setStyleSheet("font-size:24px;font-weight:bold;color:#ffffff;");
        QLabel *sub = new QLabel("DataSentry · see how the algorithm finds unusual records, and why");
        sub->setStyleSheet("color:#8fa0d6;font-size:12px;");
        tcol->addWidget(title); tcol->addWidget(sub);
        head->addLayout(tcol); head->addStretch();
        featBox = new QComboBox(); featBox->setMinimumWidth(150);
        thrSlider = new QSlider(Qt::Horizontal); thrSlider->setRange(20, 60); thrSlider->setValue(30); thrSlider->setFixedWidth(120);
        thrLbl = new QLabel("Threshold 3.0σ");
        winSpin = new QSpinBox(); winSpin->setRange(10, 100); winSpin->setValue(30); winSpin->setPrefix("Window ");
        speedSlider = new QSlider(Qt::Horizontal); speedSlider->setRange(1, 15); speedSlider->setValue(2); speedSlider->setFixedWidth(90);
        speedLbl = new QLabel("Speed");
        head->addWidget(new QLabel("Feature:")); head->addWidget(featBox); head->addSpacing(10);
        head->addWidget(thrLbl); head->addWidget(thrSlider); head->addSpacing(10);
        head->addWidget(winSpin); head->addSpacing(10);
        head->addWidget(speedLbl); head->addWidget(speedSlider);
        mainCol->addLayout(head);

        // KPI row
        QHBoxLayout *kr = new QHBoxLayout(); kr->setSpacing(10);
        for (int i = 0; i < 5; i++) {
            kpi[i] = new QLabel(); kpi[i]->setObjectName("kpi"); kpi[i]->setAlignment(Qt::AlignCenter);
            kr->addWidget(kpi[i]);
        }
        mainCol->addLayout(kr);

        // live algorithm log
        logLbl = new QLabel();
        logLbl->setStyleSheet("background:#0d1328;border:1px solid #1d2850;border-radius:10px;padding:7px 12px;font-family:Consolas,monospace;font-size:12px;");
        mainCol->addWidget(logLbl);

        // middle row
        QHBoxLayout *mid = new QHBoxLayout(); mid->setSpacing(10);
        QVBoxLayout *leftCol = new QVBoxLayout(); leftCol->setSpacing(10);
        bars = new BarWidget(&e);
        leftCol->addWidget(makePanel("ANOMALIES PER FEATURE", bars), 1);
        statTable = new QTableWidget(0, 5);
        statTable->setHorizontalHeaderLabels(QStringList() << "Feature" << "Mean" << "Std" << "Median" << "P95");
        statTable->verticalHeader()->setVisible(false);
        statTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        statTable->setSelectionMode(QAbstractItemView::NoSelection);
        statTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        leftCol->addWidget(makePanel("FEATURE STATISTICS  (hash map + BST)", statTable), 1);
        QWidget *leftW = new QWidget(); leftW->setLayout(leftCol); leftW->setFixedWidth(330);
        leftCol->setContentsMargins(0, 0, 0, 0);
        mid->addWidget(leftW);

        chart = new ChartWidget(&e);
        mid->addWidget(makePanel("DETECTION VIEW  (click a red dot)", chart), 1);

        QVBoxLayout *rightCol = new QVBoxLayout(); rightCol->setSpacing(10);
        topTable = new QTableWidget(0, 5);
        topTable->setHorizontalHeaderLabels(QStringList() << "#" << "Record" << "Feature" << "Score" << "Value");
        topTable->verticalHeader()->setVisible(false);
        topTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        topTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        topTable->setSelectionMode(QAbstractItemView::SingleSelection);
        topTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        rightCol->addWidget(makePanel("TOP ANOMALIES  (min-heap, K = 10)", topTable), 3);
        hist = new HistWidget(&e);
        rightCol->addWidget(makePanel("SCORE DISTRIBUTION", hist), 2);
        QWidget *rightW = new QWidget(); rightW->setLayout(rightCol); rightW->setFixedWidth(350);
        rightCol->setContentsMargins(0, 0, 0, 0);
        mid->addWidget(rightW);
        mainCol->addLayout(mid, 3);

        // bottom row
        QHBoxLayout *bot = new QHBoxLayout(); bot->setSpacing(10);
        whyLbl = new QLabel(); whyLbl->setWordWrap(true); whyLbl->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        whyLbl->setTextFormat(Qt::RichText);
        bot->addWidget(makePanel("WHY IS THIS RECORD UNUSUAL?", whyLbl), 3);
        graphW = new GraphWidget(&e);
        bot->addWidget(makePanel("RELATED ANOMALIES  (graph · BFS incidents)", graphW), 2);
        QWidget *botW = new QWidget(); botW->setLayout(bot); botW->setMinimumHeight(215); bot->setContentsMargins(0, 0, 0, 0);
        mainCol->addWidget(botW, 2);

        // ---------- connections ----------
        chart->onPick = [this](int rec) { select(rec); refresh(); };
        graphW->onPick = [this](int rec) { select(rec); refresh(); };
        connect(topTable, &QTableWidget::cellClicked, this, [this](int r, int) {
            select(topTable->item(r, 0)->data(Qt::UserRole).toInt()); refresh();
        });
        connect(featBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) {
            if (i >= 0) { chart->feat = i; chart->update(); refresh(); }
        });
        connect(thrSlider, &QSlider::valueChanged, this, [this](int v) {
            thrLbl->setText(QString("Threshold %1σ").arg(v / 10.0, 0, 'f', 1)); rerun();
        });
        connect(winSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { rerun(); });
        connect(bOpen, &QPushButton::clicked, this, [this]() { openCsv(); });
        connect(bSample, &QPushButton::clicked, this, [this]() { loadSample(); });
        connect(btnReplay, &QPushButton::clicked, this, [this]() { toggleReplay(); });
        connect(bStep, &QPushButton::clicked, this, [this]() {
            stopReplay();
            if (e.processed >= e.n) e.resetRun();
            e.step(); refresh();
        });
        connect(bAll, &QPushButton::clicked, this, [this]() {
            stopReplay();
            while (e.processed < e.n) e.step();
            selectTop(); refresh();
        });
        connect(bHelp, &QPushButton::clicked, this, [this]() { showHelp(); });
        connect(&timer, &QTimer::timeout, this, [this]() {
            int steps = speedSlider->value();
            for (int k = 0; k < steps && e.processed < e.n; k++) e.step();
            if (e.processed >= e.n) { stopReplay(); selectTop(); }
            refresh();
        });
        timer.setInterval(30);

        loadSample();
    }

private:
    // ---------- data ----------
    void applyDataset(const QStringList &nm, const QVector<QVector<double>> &d) {
        stopReplay();
        e.win = winSpin->value(); e.thresh = thrSlider->value() / 10.0;
        e.load(nm, d);
        featBox->blockSignals(true);
        featBox->clear(); featBox->addItems(e.names);
        featBox->blockSignals(false);
        chart->feat = 0; sel = -1; chart->sel = -1; graphW->sel = -1;
        fillStats();
        while (e.processed < e.n) e.step();
        selectTop(); refresh();
    }
    void loadSample() {
        QStringList nm; QVector<QVector<double>> d;
        makeSample(nm, d, 7 + 13 * (sampleCounter++));
        applyDataset(nm, d);
    }
    void openCsv() {
        QString path = QFileDialog::getOpenFileName(this, "Open dataset", QString(), "CSV files (*.csv *.txt);;All files (*)");
        if (path.isEmpty()) return;
        QStringList nm; QVector<QVector<double>> d; QString err;
        if (!loadCsv(path, nm, d, err)) { QMessageBox::warning(this, "DataSentry", err); return; }
        applyDataset(nm, d);
    }
    void fillStats() {
        statTable->setRowCount(e.names.size());
        for (int f = 0; f < e.names.size(); f++) {
            FeatureStats *s = e.stats.find(e.names[f]);
            statTable->setItem(f, 0, new QTableWidgetItem(e.names[f]));
            statTable->setItem(f, 1, new QTableWidgetItem(nf(s->mean)));
            statTable->setItem(f, 2, new QTableWidgetItem(nf(s->std)));
            statTable->setItem(f, 3, new QTableWidgetItem(nf(s->median)));
            statTable->setItem(f, 4, new QTableWidgetItem(nf(s->p95)));
        }
        statTable->resizeColumnsToContents();
        statTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    }

    // ---------- run control ----------
    void rerun() {
        if (e.n == 0) return;
        stopReplay();
        e.win = winSpin->value(); e.thresh = thrSlider->value() / 10.0;
        e.resetRun();
        while (e.processed < e.n) e.step();
        selectTop(); refresh();
    }
    void toggleReplay() {
        if (e.n == 0) return;
        if (replaying) { stopReplay(); refresh(); return; }
        if (e.processed >= e.n || e.processed == 0) { e.resetRun(); sel = -1; chart->sel = -1; graphW->sel = -1; selDirty = true; }
        replaying = true; timer.start();
        btnReplay->setText("⏸\nPause");
        refresh();
    }
    void stopReplay() {
        replaying = false; timer.stop();
        if (btnReplay) btnReplay->setText("▶\nReplay");
    }
    void select(int rec) { sel = rec; chart->sel = rec; graphW->sel = rec; selDirty = true; }
    void selectTop() {
        QVector<Anom> t = e.heap.sortedDesc();
        select(t.isEmpty() ? -1 : t[0].idx);
    }

    // ---------- refresh UI ----------
    void setKpi(int i, const QString &title, const QString &val, const QString &color = "#ffffff") {
        kpi[i]->setText(QString("<div style='color:#8fa0d6;font-size:10px;'>%1</div>"
                                "<div style='font-size:20px;font-weight:bold;color:%2;'>%3</div>").arg(title, color, val));
    }
    void refresh() {
        if (e.compDirty) e.updateComponents();
        int A = e.anomalies.size();
        QVector<Anom> top = e.heap.sortedDesc();
        setKpi(0, "RECORDS SCANNED", QString("%1 / %2").arg(e.processed).arg(e.n));
        setKpi(1, "ANOMALIES", QString::number(A), "#ff5c6c");
        setKpi(2, "ANOMALY RATE", e.processed ? nf(100.0 * A / e.processed, 1) + "%" : "-", "#ffb300");
        setKpi(3, "TOP SCORE", top.isEmpty() ? "-" : nf(top[0].score, 1) + "σ", "#ff8a50");
        setKpi(4, "INCIDENT CLUSTERS", QString::number(e.compCount), "#00e5ff");
        if (e.version != lastVersion || selDirty) {
            fillTop(top);
            whyLbl->setText(explain(sel));
            lastVersion = e.version; selDirty = false;
        }
        logLbl->setText(logText());
        chart->update(); bars->update(); hist->update(); graphW->update();
    }
    void fillTop(const QVector<Anom> &top) {
        topTable->setRowCount(top.size());
        for (int r = 0; r < top.size(); r++) {
            const Anom &a = top[r];
            QTableWidgetItem *rk = new QTableWidgetItem(QString::number(r + 1));
            rk->setData(Qt::UserRole, a.idx);
            topTable->setItem(r, 0, rk);
            topTable->setItem(r, 1, new QTableWidgetItem("#" + QString::number(a.idx)));
            topTable->setItem(r, 2, new QTableWidgetItem(e.names[a.feat]));
            QTableWidgetItem *sc = new QTableWidgetItem(nf(a.score, 1) + "σ");
            sc->setForeground(QColor(a.score >= 5 ? "#ff5c6c" : "#ffb300"));
            topTable->setItem(r, 3, sc);
            topTable->setItem(r, 4, new QTableWidgetItem(nf(a.value)));
            if (a.idx == sel) topTable->selectRow(r);
        }
        topTable->resizeColumnsToContents();
        topTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    }
    QString logText() {
        if (e.n == 0) return "";
        if (e.processed == 0)
            return "Ready. Press <b>▶ Replay</b> to watch the algorithm scan the data record by record, or <b>⏩ Show all</b> for instant results.";
        if (e.processed >= e.n)
            return QString("<span style='color:#69f0ae;'>✔ Scan complete</span> · %1 records · %2 anomalies · the heap kept the top %3 · "
                           "the graph linked them into %4 incident(s). Click any red dot or table row to see <i>why</i>.")
                .arg(e.n).arg(e.anomalies.size()).arg(e.heap.size()).arg(e.compCount);
        int f = featBox->currentIndex(), i = e.processed - 1;
        if (f < 0) return "";
        double den = e.wDen[f][i], m = e.wMean[f][i], v = e.data[f][i];
        if (den <= 0)
            return QString("Record #%1 · sliding window is warming up (needs 8 records before it can judge)").arg(i);
        bool bad = std::fabs(e.zs[f][i]) >= e.thresh;
        return QString("Record #%1 · %2 = %3 · window (last %4) mean %5, allowed band [%6, %7] → %8")
            .arg(i).arg(e.names[f]).arg(v, 0, 'f', 2).arg(e.win).arg(m, 0, 'f', 2)
            .arg(m - e.thresh * den, 0, 'f', 2).arg(m + e.thresh * den, 0, 'f', 2)
            .arg(bad ? QString("<span style='color:#ff5c6c;font-weight:bold;'>OUTSIDE BAND → ANOMALY (%1σ)</span>").arg(std::fabs(e.zs[f][i]), 0, 'f', 1)
                     : QString("<span style='color:#69f0ae;'>inside band, normal</span>"));
    }

    // ---------- "why is it unusual?" ----------
    QString explain(int rec) {
        if (rec < 0 || rec >= e.processed)
            return "<span style='color:#8fa0d6;'>Click a red dot on the chart, a node in the graph, or a row in the Top Anomalies table "
                   "to see why that record was flagged.</span>";
        int node = e.nodeOfRecord[rec];
        if (node < 0) return QString("Record #%1 is normal (highest score %2σ, below the threshold).").arg(rec).arg(e.recScore[rec], 0, 'f', 1);
        const Anom &a = e.anomalies[node];
        int f = a.feat, n = e.n;
        double z = (a.value - a.mean) / a.std;
        int rank = e.bsts[f]->rank(a.value);
        QString s;
        s += QString("<b style='font-size:15px;'>Record #%1</b> &nbsp; <span style='color:#ff5c6c;font-weight:bold;'>ANOMALY · %2σ</span><br>")
                 .arg(rec).arg(a.score, 0, 'f', 1);
        s += QString("<b>1 · Sliding window:</b> <b>%1</b> = %2, but the previous %3 records averaged %4 (σ ≈ %5). "
                     "That is <b>%6σ %7</b> the recent normal.<br>")
                 .arg(e.names[f]).arg(a.value, 0, 'f', 2).arg(e.win).arg(a.mean, 0, 'f', 2).arg(a.std, 0, 'f', 2)
                 .arg(std::fabs(z), 0, 'f', 1).arg(z > 0 ? "above" : "below");
        double pct = z > 0 ? 100.0 * rank / n : 100.0 * std::max(0, n - rank - 1) / n;
        s += QString("<b>2 · BST rank:</b> %1 than <b>%2%</b> of all %3 values in this column.<br>")
                 .arg(z > 0 ? "larger" : "smaller").arg(pct, 0, 'f', 1).arg(n);
        if (rec > 0) {
            double jump = e.data[f][rec] - e.data[f][rec - 1];
            s += QString("<b>3 · Sudden change:</b> %1%2 compared with the record just before it.<br>")
                     .arg(jump >= 0 ? "+" : "").arg(jump, 0, 'f', 2);
        }
        QStringList also;
        for (int g = 0; g < e.names.size(); g++)
            if (g != f && std::fabs(e.zs[g][rec]) >= e.thresh)
                also << QString("%1 (%2σ)").arg(e.names[g]).arg(std::fabs(e.zs[g][rec]), 0, 'f', 1);
        if (!also.isEmpty()) s += "<b>4 · Also unusual in:</b> " + also.join(", ") + " – several features broke at once.<br>";
        if (e.comp.size() == e.anomalies.size()) {
            int c = e.comp[node]; QStringList mem; int cnt = 0;
            for (int k = 0; k < e.anomalies.size(); k++)
                if (e.comp[k] == c) { cnt++; if (k != node && mem.size() < 7) mem << "#" + QString::number(e.anomalies[k].idx); }
            if (cnt > 1)
                s += QString("<b>5 · Graph:</b> part of incident %1 with %2 linked anomalies: %3%4")
                         .arg(c + 1).arg(cnt).arg(mem.join(", ")).arg(cnt - 1 > mem.size() ? " …" : "");
            else s += "<b>5 · Graph:</b> an isolated anomaly (no related anomalies nearby).";
        }
        return s;
    }

    void showHelp() {
        QMessageBox::information(this, "How DataSentry works",
                                 "1. Load a CSV (numeric columns) or use the sample data.\n"
                                 "2. Each record is compared with a SLIDING WINDOW of the last N records; if a value leaves the band (mean ± threshold × σ) it is an anomaly.\n"
                                 "3. A MIN-HEAP keeps the top 10 most anomalous records.\n"
                                 "4. A HASH MAP stores statistics per feature; a BST keeps every column's values ordered (median, P95, rank).\n"
                                 "5. A GRAPH links anomalies that are close in time or share a feature; BFS finds incident clusters.\n\n"
                                 "Press ▶ Replay to watch it discover anomalies step by step, and click a red dot to see why it is unusual.");
    }
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    DashWindow w;
    w.show();
    return a.exec();
}