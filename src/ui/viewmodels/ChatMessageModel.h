// ============================================================================
// ARCHIVO: src/ui/viewmodels/ChatMessageModel.h
// RESPONSABILIDAD ÚNICA (SRP): Modelo incremental para ListView de chat.
// Actualiza la última burbuja in-place durante el streaming sin resetear el scroll.
// ============================================================================
#pragma once

#include <QAbstractListModel>
#include <QStringList>

class ChatMessageModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        TextRole = Qt::UserRole + 1
    };

    explicit ChatMessageModel(QObject *parent = nullptr) : QAbstractListModel(parent) {}

    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : m_messages.size();
    }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid() || index.row() < 0 || index.row() >= m_messages.size())
            return {};
        if (role == TextRole || role == Qt::DisplayRole)
            return m_messages.at(index.row());
        return {};
    }

    QHash<int, QByteArray> roleNames() const override {
        return { { TextRole, "messageText" } };
    }

    void append(const QString &msg) {
        const int row = m_messages.size();
        beginInsertRows(QModelIndex(), row, row);
        m_messages.append(msg);
        endInsertRows();
    }

    void insertAt(int idx, const QString &msg) {
        const int clamped = qBound(0, idx, m_messages.size());
        beginInsertRows(QModelIndex(), clamped, clamped);
        m_messages.insert(clamped, msg);
        endInsertRows();
    }

    void updateLast(const QString &msg) {
        if (m_messages.isEmpty()) {
            append(msg);
            return;
        }
        const int lastRow = m_messages.size() - 1;
        m_messages[lastRow] = msg;
        const QModelIndex idx = index(lastRow, 0);
        emit dataChanged(idx, idx, { TextRole, Qt::DisplayRole });
    }

    void removeLast() {
        if (m_messages.isEmpty()) return;
        const int lastRow = m_messages.size() - 1;
        beginRemoveRows(QModelIndex(), lastRow, lastRow);
        m_messages.removeLast();
        endRemoveRows();
    }

    void clear() {
        if (m_messages.isEmpty()) return;
        beginResetModel();
        m_messages.clear();
        endResetModel();
    }

    void setAll(const QStringList &list) {
        beginResetModel();
        m_messages = list;
        endResetModel();
    }

    bool isEmpty() const { return m_messages.isEmpty(); }
    int size() const { return m_messages.size(); }
    const QString& last() const { return m_messages.last(); }
    QStringList toStringList() const { return m_messages; }

private:
    QStringList m_messages;
};
