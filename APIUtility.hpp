#ifndef APIUTILITY_HPP
#define APIUTILITY_HPP

#include<QFile>
#include<QJsonParseError>
#include<QHttpServer>
#include<algorithm>

#include"Structs.hpp"

static std::optional<QByteArray> readFileToByteArray(const QString &path)
{
    auto file = QFile{path};

    if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return std::nullopt;

    return file.readAll();
}

static std::optional<QJsonArray> byteArrayToJSONArray(const QByteArray &array)
{
    auto error = QJsonParseError{};
    const auto json = QJsonDocument::fromJson(array, &error);
    if(error.error || !json.isArray())
        return std::nullopt;

    return json.array();
}

static std::optional<QJsonObject> byteArrayToJSONObject(const QByteArray &array)
{
    auto error = QJsonParseError{};
    const auto json = QJsonDocument::fromJson(array, &error);
    if(error.error || !json.isObject())
        return std::nullopt;

    return json.object();
}

template<typename K = qint64, typename T = void>
static IdMap<K, T> tryLoadFromFile(const FactoryFromJSON<T> &factory, const QString &path)
{
    const auto optionalByteArray = readFileToByteArray(path);

    if(!optionalByteArray.has_value())
    {
        qDebug() << "Reading file " << path << "failed";
        return IdMap<K, T>();
    }

    const auto optionalArray = byteArrayToJSONArray(optionalByteArray.value());
    if(!optionalArray.has_value())
    {
        qDebug() << "Content of file " << path << "is not a json array";
        return IdMap<K, T>();
    }

    return IdMap<K, T>(factory, optionalArray.value());

}

static QByteArray getValueFromHeader(const QList<QPair<QByteArray, QByteArray>> &headers, QByteArrayView headerName)
{
    for(const auto &[key, value] : headers)
    {
        if(key.compare(headerName, Qt::CaseInsensitive) == 0)
            return value;
    }
    return QByteArray();
}

static std::optional<QString> getTokenFromRequest(const QHttpServerRequest &request)
{
    auto token = std::optional<QString>{};
    auto bytes = getValueFromHeader(request.headers(), "token");
    if(!bytes.isEmpty())
        token = bytes;

    return token;
}

//QUIZ SPEICIFIC
QMap<qint64, QList<Question>> mapQuestionsByCategory(const IdMap<qint64, Category> &categories, const IdMap<qint64, Question> &questions)
{
    auto result = QMap<qint64, QList<Question>>{};
    for(auto &category: categories)
    {
        result.insert(category.id, QList<Question>{});
    }

    for(auto &question: questions)
    {
        result[question.categoryId].append(question);
    }

    return result;
}

/*
QList<Question> generateQuestions(const QMap<qint64, QList<Question>> &questionsByCategories, const QList<qint64> &categories, qint64 n = QUESTIONS_NUMBER)
{
    auto questions = QList<Question>{};
    for(auto c: categories)
    {
        questions.append(questionsByCategories[c]);
    }
    for(auto i = 0; i<questions.size(); i++)
    {
        auto j = random_int(0, questions.size()-1);

        if(i == j) continue;
        auto temp = questions[i];
        questions[i] = questions[j];
        questions[j] = temp;

    }

    return QList<Question>(questions.begin(), questions.begin() + n);
}
*/

QList<Question> generateQuestions(const QMap<qint64, QList<Question>> &questionsByCategories, const QList<qint64> &categories, qint64 n = QUESTIONS_NUMBER)
{
    auto result = QList<Question>{};
    auto questionsByCategoriesRequired = QList<QList<Question>>{};

    for(auto c: categories)
    {
        questionsByCategoriesRequired.append(questionsByCategories[c]);
        auto &questions = questionsByCategoriesRequired[questionsByCategoriesRequired.size()-1];
        for(auto i = 0; i<questions.size(); i++)
        {
            auto j = random_int(0, questions.size()-1);

            if(i == j) continue;
            auto temp = questions[i];
            questions[i] = questions[j];
            questions[j] = temp;
        }
    }
    auto k = 0;
    while(n > 0)
    {
        for(auto i = 0; i<questionsByCategoriesRequired.size() && n > 0; i++)
        {
            result.append(questionsByCategoriesRequired[i][k]);
            n--;
        }
        k++;
    }
    for(auto i = 0; i<result.size(); i++)
    {
        qDebug() <<result.size();
        auto j = random_int(0, result.size()-1);

        if(i == j) continue;
        auto temp = result[i];
        result[i] = result[j];
        result[j] = temp;

    }
    return result;
}


#endif // APIUTILITY_HPP
