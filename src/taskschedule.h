#ifndef TASKSCHEDULE_H
#define TASKSCHEDULE_H

#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QTime>

namespace TaskSchedule {

inline QDate resolveCurrentOccurrenceDate(const QString &repeatJson,
                                          const QString &nextOccurrence,
                                          const QString &dueDate = QString())
{
    const QDate nextOccDate = QDate::fromString(nextOccurrence.trimmed(), QStringLiteral("yyyy-MM-dd"));
    if (nextOccDate.isValid()) {
        return nextOccDate;
    }

    QJsonObject obj;
    const QJsonDocument doc = QJsonDocument::fromJson(repeatJson.toUtf8());
    if (doc.isObject()) {
        obj = doc.object();
    }

    QString dateStr = obj.value(QStringLiteral("startDate")).toString().trimmed();
    if (dateStr.isEmpty()) {
        dateStr = obj.value(QStringLiteral("start")).toString().trimmed();
    }
    if (dateStr.isEmpty()) {
        dateStr = dueDate.trimmed();
    }

    QDate baseDate = QDate::fromString(dateStr, QStringLiteral("yyyy-MM-dd"));
    if (!baseDate.isValid()) {
        baseDate = QDate::currentDate();
    }

    QString type = obj.value(QStringLiteral("type")).toString();
    if (type.isEmpty()) {
        type = obj.value(QStringLiteral("unit")).toString();
    }
    if (type == QLatin1String("week")) {
        QJsonArray daysArr = obj.value(QStringLiteral("days")).toArray();
        if (daysArr.isEmpty()) {
            daysArr = obj.value(QStringLiteral("weekdays")).toArray();
        }
        if (!daysArr.isEmpty()) {
            for (int offset = 0; offset < 7; ++offset) {
                const QDate candidate = baseDate.addDays(offset);
                const int jsDay = candidate.dayOfWeek() % 7;
                for (const QJsonValue &v : std::as_const(daysArr)) {
                    if (v.toInt(-1) == jsDay) {
                        return candidate;
                    }
                }
            }
        }
    }

    return baseDate;
}

inline QString computeNextOccurrence(const QString &repeatJson, const QDate &fromDate)
{
    if (repeatJson.trimmed().isEmpty()) {
        return QString();
    }

    const QJsonDocument doc = QJsonDocument::fromJson(repeatJson.toUtf8());
    if (!doc.isObject()) {
        return QString();
    }

    const QJsonObject obj = doc.object();
    QString type = obj.value(QStringLiteral("type")).toString();
    if (type.isEmpty()) {
        type = obj.value(QStringLiteral("unit")).toString();
    }
    int interval = obj.value(QStringLiteral("interval")).toInt(1);
    if (interval < 1) {
        interval = 1;
    }

    const QDate baseDate = fromDate.isValid() ? fromDate : QDate::currentDate();
    QDate nextDate = baseDate;

    if (type == QLatin1String("day")) {
        nextDate = baseDate.addDays(interval);
    } else if (type == QLatin1String("week")) {
        QJsonArray daysArr = obj.value(QStringLiteral("days")).toArray();
        if (daysArr.isEmpty()) {
            daysArr = obj.value(QStringLiteral("weekdays")).toArray();
        }

        if (!daysArr.isEmpty()) {
            QList<int> targetDays;
            for (const QJsonValue &v : std::as_const(daysArr)) {
                targetDays << v.toInt();
            }

            bool found = false;
            for (int offset = 1; offset <= 7 * interval; ++offset) {
                const QDate test = baseDate.addDays(offset);
                const int jsDay = test.dayOfWeek() % 7; // Mon=1..Sat=6, Sun=0
                if (targetDays.contains(jsDay)) {
                    nextDate = test;
                    found = true;
                    break;
                }
            }
            if (!found) {
                nextDate = baseDate.addDays(7 * interval);
            }
        } else {
            nextDate = baseDate.addDays(7 * interval);
        }
    } else if (type == QLatin1String("month")) {
        nextDate = baseDate.addMonths(interval);
    } else if (type == QLatin1String("year")) {
        nextDate = baseDate.addYears(interval);
    } else {
        nextDate = baseDate.addDays(1);
    }

    return nextDate.toString(QStringLiteral("yyyy-MM-dd"));
}

inline bool isDateTimeOverdue(const QDate &date, const QString &timeStr, const QDateTime &now)
{
    if (!date.isValid()) {
        return false;
    }
    const QString trimmedTime = timeStr.trimmed();
    if (trimmedTime.isEmpty()) {
        return date < now.date();
    }
    QTime time = QTime::fromString(trimmedTime, QStringLiteral("hh:mm"));
    if (!time.isValid()) {
        time = QTime::fromString(trimmedTime, QStringLiteral("h:mm"));
    }
    if (!time.isValid()) {
        return date < now.date();
    }
    return QDateTime(date, time) < now;
}

inline bool isTaskOverdue(const QString &dueDateStr,
                          const QString &dueTimeStr,
                          const QString &repeatJson,
                          const QString &nextOccurrence,
                          const QDateTime &now = QDateTime::currentDateTime())
{
    if (!repeatJson.trimmed().isEmpty()) {
        const QJsonDocument doc = QJsonDocument::fromJson(repeatJson.toUtf8());
        if (doc.isObject()) {
            const QJsonObject obj = doc.object();
            QString type = obj.value(QStringLiteral("type")).toString();
            if (type.isEmpty()) {
                type = obj.value(QStringLiteral("unit")).toString();
            }
            if (!type.isEmpty()) {
                QString dateStr = nextOccurrence.trimmed();
                if (dateStr.isEmpty()) {
                    dateStr = obj.value(QStringLiteral("startDate")).toString().trimmed();
                }
                if (dateStr.isEmpty()) {
                    dateStr = obj.value(QStringLiteral("start")).toString().trimmed();
                }
                if (dateStr.isEmpty()) {
                    dateStr = dueDateStr.trimmed();
                }
                if (dateStr.isEmpty()) {
                    return false;
                }

                const QDate occDate = resolveCurrentOccurrenceDate(repeatJson, nextOccurrence, dueDateStr);
                if (!occDate.isValid()) {
                    return false;
                }

                QString timeStr = obj.value(QStringLiteral("time")).toString().trimmed();
                if (timeStr.isEmpty()) {
                    timeStr = dueTimeStr.trimmed();
                }
                return isDateTimeOverdue(occDate, timeStr, now);
            }
        }
    }

    if (dueDateStr.trimmed().isEmpty()) {
        return false;
    }
    const QDate dueDate = QDate::fromString(dueDateStr.trimmed(), QStringLiteral("yyyy-MM-dd"));
    return isDateTimeOverdue(dueDate, dueTimeStr, now);
}

} // namespace TaskSchedule

#endif // TASKSCHEDULE_H
