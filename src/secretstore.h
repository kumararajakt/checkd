#ifndef SECRETSTORE_H
#define SECRETSTORE_H

#include <QString>
#include <functional>
#include <optional>

class SecretStore
{
public:
    struct Backend {
        std::function<bool(const QString &key, const QString &label, const QString &value)> store;
        std::function<std::optional<QString>(const QString &key)> retrieve;
        std::function<bool(const QString &key)> remove;
    };

    static bool store(const QString &key, const QString &label, const QString &value);
    static std::optional<QString> retrieve(const QString &key);
    static bool remove(const QString &key);

    // For unit tests: override or reset the keyring backend.
    static void setBackendForTesting(std::optional<Backend> backend);
};

#endif // SECRETSTORE_H
