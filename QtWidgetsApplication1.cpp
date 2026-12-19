// Binomial Heap Visualizer - Qt version (Qt 5 or Qt 6, Widgets)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QMessageBox>
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
using namespace std;

// ================= DATA STRUCTURE (same as the Windows version) =================
class Node {
public:
    int key;
    int degree = 0;
    Node* parent = nullptr;
    Node* child = nullptr;
    Node* sibling = nullptr;
    Node(int value) : key(value) {}
};

class BinomialHeap {
private:
    Node* head = nullptr;

    void report(const string& text, Node* roots, Node* a = nullptr, Node* b = nullptr) {
        if (onStep) onStep(text, roots, a, b);
    }

    void linkTrees(Node* y, Node* z) {
        y->parent = z;
        y->sibling = z->child;
        z->child = y;
        z->degree++;
    }

    Node* mergeRootLists(Node* h1, Node* h2) {
        if (h1 == nullptr) return h2;
        if (h2 == nullptr) return h1;
        Node* newHead = nullptr;
        Node* tail = nullptr;
        while (h1 != nullptr && h2 != nullptr) {
            Node* selected;
            if (h1->degree <= h2->degree) { selected = h1; h1 = h1->sibling; }
            else { selected = h2; h2 = h2->sibling; }
            if (newHead == nullptr) newHead = tail = selected;
            else { tail->sibling = selected; tail = selected; }
        }
        tail->sibling = (h1 != nullptr) ? h1 : h2;
        return newHead;
    }

    Node* unionHeaps(Node* h1, Node* h2) {
        Node* newHead = mergeRootLists(h1, h2);
        if (newHead == nullptr) return nullptr;
        report("Root lists merged in order of degree.", newHead);

        Node* prev = nullptr;
        Node* curr = newHead;
        Node* next = curr->sibling;

        while (next != nullptr) {
            if (curr->degree != next->degree ||
                (next->sibling != nullptr && next->sibling->degree == curr->degree)) {
                prev = curr;
                curr = next;
            }
            else {
                report("Two B" + to_string(curr->degree) + " trees: link roots " + to_string(curr->key) +
                    " and " + to_string(next->key) + ".", newHead, curr, next);
                Node* parentNode;
                Node* childNode;
                if (curr->key <= next->key) {
                    curr->sibling = next->sibling;
                    parentNode = curr;
                    childNode = next;
                }
                else {
                    if (prev == nullptr) newHead = next;
                    else prev->sibling = next;
                    parentNode = next;
                    childNode = curr;
                    curr = next;
                }
                linkTrees(childNode, parentNode);
                report(to_string(childNode->key) + " is now a child of " +
                    to_string(parentNode->key) + " (B" + to_string(parentNode->degree) + ").",
                    newHead, parentNode, childNode);
            }
            next = curr->sibling;
        }
        return newHead;
    }

    Node* findInTree(Node* root, int value) {
        if (root == nullptr) return nullptr;
        if (root->key == value) return root;
        for (Node* c = root->child; c != nullptr; c = c->sibling) {
            Node* result = findInTree(c, value);
            if (result != nullptr) return result;
        }
        return nullptr;
    }

    Node* reverseChildren(Node* node) {
        Node* previous = nullptr;
        while (node != nullptr) {
            Node* next = node->sibling;
            node->sibling = previous;
            node->parent = nullptr;
            previous = node;
            node = next;
        }
        return previous;
    }

    void destroyTree(Node* root) {
        if (root == nullptr) return;
        Node* c = root->child;
        while (c != nullptr) {
            Node* next = c->sibling;
            destroyTree(c);
            c = next;
        }
        delete root;
    }

    void collectKeys(Node* node, vector<int>& out) const {
        if (node == nullptr) return;
        out.push_back(node->key);
        collectKeys(node->child, out);
        collectKeys(node->sibling, out);
    }

    void removeRoot(Node* target) {
        Node* previous = nullptr;
        Node* current = head;
        while (current != target) {
            previous = current;
            current = current->sibling;
        }
        if (previous == nullptr) head = target->sibling;
        else previous->sibling = target->sibling;

        Node* children = reverseChildren(target->child);
        delete target;
        head = unionHeaps(head, children);
    }

public:
    function<void(const string&, Node*, Node*, Node*)> onStep;

    BinomialHeap() = default;
    BinomialHeap(const BinomialHeap&) = delete;
    BinomialHeap& operator=(const BinomialHeap&) = delete;
    ~BinomialHeap() { clear(); }

    void clear() {
        while (head != nullptr) {
            Node* next = head->sibling;
            destroyTree(head);
            head = next;
        }
    }

    Node* roots() const { return head; }

    vector<int> keys() const {
        vector<int> out;
        collectKeys(head, out);
        return out;
    }

    Node* findNode(int value) {
        for (Node* c = head; c != nullptr; c = c->sibling) {
            Node* result = findInTree(c, value);
            if (result != nullptr) return result;
        }
        return nullptr;
    }

    void insert(int value) { head = unionHeaps(head, new Node(value)); }

    Node* minimumNode() {
        Node* best = head;
        for (Node* c = head; c != nullptr; c = c->sibling)
            if (c->key < best->key) best = c;
        return best;
    }

    Node* maximumNode() { return maxFrom(head); }

    Node* maxFrom(Node* node) {
        if (node == nullptr) return nullptr;
        Node* best = node;
        for (Node* other : { maxFrom(node->child), maxFrom(node->sibling) })
            if (other != nullptr && other->key > best->key) best = other;
        return best;
    }

    bool extractMinimum(int& result) {
        if (head == nullptr) return false;
        Node* minNode = minimumNode();
        result = minNode->key;
        report("Minimum root is " + to_string(result) + ". Remove it.", head, minNode);
        removeRoot(minNode);
        return true;
    }

    bool decreaseKey(int oldValue, int newValue) {
        Node* current = findNode(oldValue);
        if (current == nullptr || newValue >= oldValue) return false;
        current->key = newValue;
        report("Key " + to_string(oldValue) + " changed to " + to_string(newValue) + ".", head, current);
        while (current->parent != nullptr && current->key < current->parent->key) {
            swap(current->key, current->parent->key);
            current = current->parent;
            report("Smaller than its parent: swap upward.", head, current);
        }
        return true;
    }

    bool deleteKey(int value) {
        Node* target = findNode(value);
        if (target == nullptr) return false;
        report("Delete " + to_string(value) + ": move it up to the root.", head, target);
        while (target->parent != nullptr) {
            swap(target->key, target->parent->key);
            target = target->parent;
            report("Swap with parent.", head, target);
        }
        removeRoot(target);
        return true;
    }

    void merge(BinomialHeap& other) {
        if (this == &other) return;
        head = unionHeaps(head, other.head);
        other.head = nullptr;
    }
};

// ================= SNAPSHOTS (same as the Windows version) =================
struct Item { int key; double x; int level; int parent; bool mark; };
struct Label { int item; int degree; };
struct Frame {
    string text;
    vector<Item> items;
    vector<Label> labels;
    double width = 0;
    int depth = 0;
};

int layout(Frame& f, Node* n, int level, int parent, double& column, Node* a, Node* b) {
    int me = (int)f.items.size();
    f.items.push_back({ n->key, 0, level, parent, n == a || n == b });
    f.depth = max(f.depth, level);
    vector<Node*> kids;
    for (Node* c = n->child; c != nullptr; c = c->sibling) kids.push_back(c);
    reverse(kids.begin(), kids.end());
    if (kids.empty()) {
        f.items[me].x = column;
        column += 1;
    }
    else {
        int last = me;
        for (Node* c : kids) last = layout(f, c, level + 1, me, column, a, b);
        f.items[me].x = f.items[last].x;
    }
    return me;
}

Frame capture(const string& text, Node* roots, Node* a, Node* b) {
    Frame f;
    f.text = text;
    double column = 0;
    for (Node* r = roots; r != nullptr; r = r->sibling) {
        int index = layout(f, r, 0, -1, column, a, b);
        f.labels.push_back({ index, r->degree });
        column += 0.7;
    }
    f.width = max(0.0, column - 0.7);
    return f;
}

// ================= VISUALIZATION: the drawing area (Qt) =================
class Canvas : public QWidget {
public:
    vector<Frame> frames;
    size_t shown = 0;

    Canvas() { setMinimumSize(600, 350); }

    void showFrame(size_t i) { shown = i; update(); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        if (frames.empty()) return;
        const Frame& f = frames[shown];

        QString title = QString("Step %1 of %2:  %3").arg(shown + 1).arg(frames.size())
            .arg(QString::fromStdString(f.text));
        p.setPen(Qt::black);
        p.drawText(12, 20, title);
        if (f.items.empty()) return;

        const int W = width(), H = height(), TOP = 30;
        double needW = f.width * 56 + 60, needH = f.depth * 70 + 80;
        double scale = min(1.0, min(W / needW, (H - TOP - 10) / needH));
        scale = max(scale, 0.15);
        int radius = max(4, (int)(20 * scale));
        double left = (W - f.width * 56 * scale) / 2;
        auto px = [&](const Item& i) { return (int)(left + i.x * 56 * scale); };
        auto py = [&](const Item& i) { return (int)(TOP + (45 + i.level * 70) * scale); };

        QFont font = p.font();
        font.setPixelSize(max(9, (int)(16 * scale)));
        p.setFont(font);

        p.setPen(QPen(Qt::black, 1));
        for (const Item& i : f.items) {                       // tree edges
            if (i.parent < 0) continue;
            const Item& par = f.items[i.parent];
            p.drawLine(px(i), py(i), px(par), py(par));
        }
        p.setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine)); // root list
        for (size_t k = 1; k < f.labels.size(); k++) {
            const Item& a = f.items[f.labels[k - 1].item];
            const Item& b = f.items[f.labels[k].item];
            p.drawLine(px(a) + radius, py(a), px(b) - radius, py(b));
        }

        p.setPen(Qt::black);
        for (const Label& l : f.labels) {                     // B0, B1, ...
            const Item& i = f.items[l.item];
            QRect r(px(i) - 30, py(i) - radius - 24, 60, 18);
            p.drawText(r, Qt::AlignCenter, "B" + QString::number(l.degree));
        }
        for (const Item& i : f.items) {                       // nodes
            p.setPen(Qt::black);
            p.setBrush(i.mark ? QColor(255, 200, 80) : QColor(214, 234, 248));
            p.drawEllipse(QPoint(px(i), py(i)), radius, radius);
            QRect r(px(i) - radius, py(i) - radius, 2 * radius, 2 * radius);
            p.drawText(r, Qt::AlignCenter, QString::number(i.key));
        }
    }
};

// ================= GUI: window, buttons, actions (Qt) =================
const int MAX_NODES = 127;
const QString DATA_FILE = "heap_data.txt";

BinomialHeap heapData;
int nodeCount = 0;
Canvas* canvas;
QTimer* timer;
QLineEdit* editValue, * editNew;
QWidget* window;

void addFrame(const string& text, Node* a = nullptr, Node* b = nullptr) {
    canvas->frames.push_back(capture(text, heapData.roots(), a, b));
}

void message(const QString& text) {
    QMessageBox::information(window, "Binomial Heap", text);
}

// ----- files -----
bool saveToFile() {
    QFile file(DATA_FILE);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return false;
    QTextStream out(&file);
    for (int key : heapData.keys()) out << key << '\n';
    return true;
}

void loadFromFile() {
    QFile file(DATA_FILE);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;   // no file yet
    QTextStream in(&file);
    while (nodeCount < MAX_NODES && !in.atEnd()) {
        bool ok;
        int v = in.readLine().trimmed().toInt(&ok);
        if (ok) { heapData.insert(v); nodeCount++; }
    }
}

// ----- input -----
bool readNumbers(QLineEdit* edit, vector<int>& out) {
    const QStringList words = edit->text().split(QRegularExpression("[,\\s]+"), Qt::SkipEmptyParts);
    for (const QString& w : words) {
        bool ok;
        int v = w.toInt(&ok);
        if (!ok || v < -999999 || v > 999999) return false;
        out.push_back(v);
    }
    return !out.empty();
}

void startAnimation() {
    canvas->showFrame(0);
    timer->stop();
    if (canvas->frames.size() > 1) timer->start(900);
}

enum Action { ACT_INSERT, ACT_DELETE, ACT_DECREASE, ACT_EXTRACT, ACT_FIND_MIN, ACT_FIND_MAX, ACT_MERGE, ACT_RANDOM, ACT_CLEAR };

void runAction(Action id) {
    vector<int> values, newer;
    bool needsValue = id == ACT_INSERT || id == ACT_DELETE || id == ACT_DECREASE || id == ACT_MERGE;
    if (needsValue && !readNumbers(editValue, values)) {
        message("Enter a whole number (-999999 to 999999) in Value.");
        return;
    }
    if (id == ACT_DECREASE) {
        if (!readNumbers(editNew, newer)) { message("Enter the new value."); return; }
        if (newer[0] >= values[0]) { message("New value must be smaller."); return; }
    }
    if ((id == ACT_DELETE || id == ACT_DECREASE) && !heapData.findNode(values[0])) {
        message("Value not found.");
        return;
    }
    if ((id == ACT_EXTRACT || id == ACT_FIND_MIN || id == ACT_FIND_MAX) && !heapData.roots()) {
        message("Heap is empty.");
        return;
    }
    int adding = id == ACT_RANDOM ? 1 : (id == ACT_INSERT || id == ACT_MERGE) ? (int)values.size() : 0;
    if (nodeCount + adding > MAX_NODES) { message("The view is limited to 127 nodes."); return; }

    canvas->frames.clear();
    if (id == ACT_INSERT || id == ACT_RANDOM) {
        if (id == ACT_RANDOM) values = { (int)QRandomGenerator::global()->bounded(100) };
        for (int v : values) { heapData.insert(v); nodeCount++; }
        addFrame("Insert finished.");
    }
    else if (id == ACT_DELETE) {
        heapData.deleteKey(values[0]);
        nodeCount--;
        addFrame("Deleted " + to_string(values[0]) + ".");
    }
    else if (id == ACT_DECREASE) {
        heapData.decreaseKey(values[0], newer[0]);
        addFrame("Decrease key finished.");
    }
    else if (id == ACT_EXTRACT) {
        int result = 0;
        heapData.extractMinimum(result);
        nodeCount--;
        addFrame("Extracted minimum = " + to_string(result) + ".");
    }
    else if (id == ACT_FIND_MIN || id == ACT_FIND_MAX) {
        Node* n = id == ACT_FIND_MIN ? heapData.minimumNode() : heapData.maximumNode();
        addFrame(string(id == ACT_FIND_MIN ? "Minimum = " : "Maximum = ") + to_string(n->key), n);
    }
    else if (id == ACT_MERGE) {
        BinomialHeap second;
        for (int v : values) second.insert(v);
        nodeCount += (int)values.size();
        canvas->frames.push_back(capture("The second heap, before merging.", second.roots(), nullptr, nullptr));
        heapData.merge(second);
        addFrame("Heaps merged.");
    }
    else if (id == ACT_CLEAR) {
        heapData.clear();
        nodeCount = 0;
        addFrame("Heap cleared.");
    }
    if (id != ACT_FIND_MIN && id != ACT_FIND_MAX && !saveToFile())
        message("Could not save to heap_data.txt.");
    editValue->clear();
    editNew->clear();
    editValue->setFocus();
    startAnimation();
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    heapData.onStep = [](const string& text, Node* roots, Node* a, Node* b) {
        canvas->frames.push_back(capture(text, roots, a, b));
        };

    window = new QWidget;
    window->setWindowTitle("Binomial Heap Visualizer");
    window->resize(1060, 650);

    canvas = new Canvas;
    timer = new QTimer(window);
    QObject::connect(timer, &QTimer::timeout, [] {
        if (canvas->shown + 1 < canvas->frames.size()) canvas->showFrame(canvas->shown + 1);
        else timer->stop();
        });

    editValue = new QLineEdit;
    editValue->setPlaceholderText("e.g. 10, 3, 7");
    editNew = new QLineEdit;
    editNew->setMaximumWidth(100);

    auto* inputRow = new QHBoxLayout;
    inputRow->addWidget(new QLabel("Value:"));
    inputRow->addWidget(editValue, 1);
    inputRow->addWidget(new QLabel("New value:"));
    inputRow->addWidget(editNew);

    auto* buttonRow = new QHBoxLayout;
    auto addButton = [&](const QString& name, function<void()> onClick) {
        auto* b = new QPushButton(name);
        QObject::connect(b, &QPushButton::clicked, onClick);
        buttonRow->addWidget(b);
        };
    addButton("Insert", [] { runAction(ACT_INSERT); });
    addButton("Delete", [] { runAction(ACT_DELETE); });
    addButton("Decrease Key", [] { runAction(ACT_DECREASE); });
    addButton("Extract Min", [] { runAction(ACT_EXTRACT); });
    addButton("Find Min", [] { runAction(ACT_FIND_MIN); });
    addButton("Find Max", [] { runAction(ACT_FIND_MAX); });
    addButton("Merge", [] { runAction(ACT_MERGE); });
    addButton("Random", [] { runAction(ACT_RANDOM); });
    addButton("Clear", [] { runAction(ACT_CLEAR); });
    addButton("< Back", [] { timer->stop(); if (canvas->shown > 0) canvas->showFrame(canvas->shown - 1); });
    addButton("Next >", [] { timer->stop(); if (canvas->shown + 1 < canvas->frames.size()) canvas->showFrame(canvas->shown + 1); });

    auto* layout = new QVBoxLayout(window);
    layout->addLayout(inputRow);
    layout->addLayout(buttonRow);
    layout->addWidget(canvas, 1);

    loadFromFile();
    canvas->frames.clear();           // don't replay the steps of loading
    addFrame(nodeCount > 0 ? "Loaded your saved data from heap_data.txt."
        : "Type one or more numbers (e.g. 10, 3, 7) and press Insert.");
    canvas->showFrame(0);

    window->show();
    return app.exec();
}