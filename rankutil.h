#pragma once
#ifndef RANKUTIL_H
#define RANKUTIL_H

#include <QChar>
#include <QRegularExpression>
#include <QString>

// 排行榜昵称与 CSV 导出的公共工具函数（供计时榜与经典榜复用）

inline QString rankNormalizeNickname(const QString& raw)
{
    constexpr int kMaxNicknameLength = 24;

    QString name = raw;
    static const QRegularExpression controlChars(QStringLiteral("[\\x{00}-\\x{1F}\\x{7F}]"));
    name.remove(controlChars);
    name = name.trimmed();
    if (name.size() > kMaxNicknameLength)
        name = name.left(kMaxNicknameLength);
    if (name.isEmpty())
        return QStringLiteral("Anonymous");
    return name;
}

inline QString rankCsvNickname(const QString& raw)
{
    QString nick = rankNormalizeNickname(raw);
    const QChar first = nick.front();
    if (first == '=' || first == '+' || first == '-' || first == '@')
        nick.prepend('\'');
    nick.replace("\"", "\"\"");
    return nick;
}

#endif
