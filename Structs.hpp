#ifndef STRUCTS_HPP
#define STRUCTS_HPP

#include<QJsonObject>
#include<QJsonArray>
#include<QQueue>
#include<optional>

#include"Utility.hpp"

//TODO FIX NEXT ID
const static qint64 QUESTIONS_NUMBER = 10;

struct JSONable
{
    virtual QJsonObject toJSON() const = 0;
    virtual ~JSONable() = default;
};

struct Updatable
{
    virtual bool update(const QJsonObject &json) = 0;
    virtual void updateFields(const QJsonObject &json) = 0;
    virtual ~Updatable() = default;
};

template<typename T>
struct FactoryFromJSON
{
    virtual std::optional<T> fromJSON(const QJsonObject &json) const = 0;
    virtual ~FactoryFromJSON() = default;
};

template<typename T, typename = enable_if_t<std::is_base_of_v<JSONable, T>>>
QJsonArray toJSONArrayJSONable(const QList<T> &list)
{
    auto jsonArray = QJsonArray{};
    for(const auto &e: list)
    {
        jsonArray.append(e.toJSON());
    }

    return jsonArray;
}

template<typename T>
QJsonArray toJSONArray(const QList<T> &list)
{
    auto jsonArray = QJsonArray{};
    for(const auto &e: list)
    {
        jsonArray.append(e);
    }

    return jsonArray;
}

template<typename T, typename Factory, typename = enable_if_t<std::is_base_of_v<FactoryFromJSON<T>, Factory>>>
QList<T> fromJSONArrayJSONable(const QJsonArray &jsonArray)
{
    auto list =  QList<T>{};
    for(const auto &e: jsonArray)
    {
        auto factory = Factory{};
        auto optional = factory.fromJSON(e.toObject());
        if(optional.has_value())
            list.append(optional.value());
    }

    return list;
}

template<typename T>
QList<T> fromJSONArray(const QJsonArray &jsonArray, std::function<T(QJsonValueConstRef)> const& converter)
{
    auto list =  QList<T>{};
    for(const auto &e: jsonArray)
    {
        list.append(converter(e));
    }

    return list;
}

struct Answer : public JSONable, public Updatable
{
    qint64 id; //qint8
    QString answerText;

    explicit Answer() :
        id(-1)
    {}

    explicit Answer(const QString &answerText) :
        id(nextId()),
        answerText(answerText)
    {}

    explicit Answer(qint64 id, const QString &answerText) :
        id(nextId(id)),
        answerText(answerText)
    {}

    QJsonObject toJSON() const override
    {
        return QJsonObject
            {
                {"id", id},
                {"answerText", answerText}
            };
    }

    bool update(const QJsonObject &json) override
    {
        if(!json.contains("answerText"))
            return false;

        answerText = json.value("answerText").toString();
        return true;
    }

    void updateFields(const QJsonObject &json) override
    {
        if(json.contains("answerText"))
            answerText = json.value("answerText").toString();
    }

private:
    static qint64 nextId(qint64 id = 0)
    {
        static auto lastId = qint64{1};

        if(id)
            lastId = id;
        return lastId++;
    }
};

struct AnswerFactory : public FactoryFromJSON<Answer>
{
    std::optional<Answer> fromJSON(const QJsonObject &json) const override
    {
        if(!json.contains("answerText"))
            return std::nullopt;
        if(json.contains("id"))
            return Answer
                (
                    json.value("id").toInteger(),
                    json.value("answerText").toString()
                    );
        return Answer
            (
                json.value("answerText").toString()
                );
    }
};

struct Category : public JSONable, public Updatable
{
    qint64 id; //qint8
    QString categoryText;
    QUrl iconUrl;

    explicit Category() :
        id(-1)
    {}
    explicit Category(const QString &categoryText,
                      const QUrl &iconUrl) :
        id(nextId()),
        categoryText(categoryText),
        iconUrl(iconUrl)
    {}
    explicit Category(qint64 id,const QString &categoryText,
                      const QUrl &iconUrl) :
        id(nextId(id)),
        categoryText(categoryText),
        iconUrl(iconUrl)
    {}

    QJsonObject toJSON() const override
    {
        return QJsonObject
            {
                {"id", id},
                {"categoryText", categoryText},
                {"iconUrl", iconUrl.toString()}
            };
    }

    bool update(const QJsonObject &json) override
    {
        if(!json.contains("categoryText")
            || !json.contains("iconUrl"))
            return false;

        categoryText = json.value("categoryText").toString();
        iconUrl.setPath(json.value("iconUrl").toString());
        return true;
    }

    void updateFields(const QJsonObject &json) override
    {
        if(json.contains("categoryText"))
            categoryText = json.value("categoryText").toString();
        if(json.contains("iconUrl"))
            iconUrl.setPath(json.value("iconUrl").toString());
    }

private:
    static qint64 nextId(qint64 id = 0)
    {
        static auto lastId = qint64{1};

        if(id)
            lastId = id;
        return lastId++;
    }
};

struct CategoryFactory : public FactoryFromJSON<Category>
{
    std::optional<Category> fromJSON(const QJsonObject &json) const override
    {
        if(!json.contains("categoryText")
            || !json.contains("iconUrl"))
            return std::nullopt;

        auto iconUrl = QUrl{json.value("iconUrl").toString()};

        if(json.contains("id"))
            return Category
                (
                    json.value("id").toInteger(),
                    json.value("categoryText").toString(),
                    iconUrl
                    );
        return Category
            (
                json.value("categoryText").toString(),
                iconUrl
                );
    }
};

struct Question : public JSONable, public Updatable
{
    qint64 id;
    QString questionText;

    qint64 categoryId;
    QList<Answer> answers;

    explicit Question() :
        id(-1)
    {}
    explicit Question(const QString &questionText,
                      qint64 categoryId,
                      const QList<Answer> &answers) :
        id(nextId()),
        questionText(questionText),
        categoryId(categoryId),
        answers(answers)
    {}
    explicit Question(qint64 id, const QString &questionText,
                      qint64 categoryId,
                      const QList<Answer> &answers) :
        id(nextId(id)),
        questionText(questionText),
        categoryId(categoryId),
        answers(answers)
    {}

    QJsonObject toJSON() const override
    {
        return QJsonObject
            {
                {"id", id},
                {"questionText", questionText},
                {"categoryId", categoryId},
                {"answers", toJSONArrayJSONable<Answer>(answers)}
            };
    }

    bool update(const QJsonObject &json) override
    {
        if(!json.contains("questionText")
            || !json.contains("categoryId")
            || !json.contains("answers"))
            return false;

        questionText = json.value("questionText").toString();
        categoryId = json.value("categoryId").toInteger();

        answers = fromJSONArrayJSONable<Answer, AnswerFactory>(json.value("answers").toArray());

        return true;
    }

    void updateFields(const QJsonObject &json) override
    {
        if(json.contains("questionText"))
            questionText = json.value("questionText").toString();
        if(json.contains("categoryId"))
            categoryId = json.value("categoryId").toInteger();
        if(json.contains("answers"))
            answers = fromJSONArrayJSONable<Answer, AnswerFactory>(json.value("answers").toArray());

    }

private:
    static qint64 nextId(qint64 id = 0)
    {
        static auto lastId = qint64{1};

        if(id)
            lastId = id;
        return lastId++;
    }
};

struct QuestionFactory : public FactoryFromJSON<Question>
{
    std::optional<Question> fromJSON(const QJsonObject &json) const override
    {
        if(!json.contains("questionText")
            || !json.contains("categoryId")
            || !json.contains("answers"))
            return std::nullopt;

        auto categoryId = json.value("categoryId").toInteger();

        if(json.contains("id"))
            return Question
                (
                    json.value("id").toInteger(),
                    json.value("questionText").toString(),
                    categoryId,
                    fromJSONArrayJSONable<Answer, AnswerFactory>(json.value("answers").toArray())
                    );
        return Question
            (
                json.value("questionText").toString(),
                categoryId,
                fromJSONArrayJSONable<Answer, AnswerFactory>(json.value("answers").toArray())
                );
    }
};

struct QuestionAnswers : public JSONable, public Updatable
{
    qint64 id;

    QList<qint64> answersIds;

    explicit QuestionAnswers() :
        id(-1)
    {}
    explicit QuestionAnswers(const QList<qint64> &answersIds) :
        id(nextId()),
        answersIds(answersIds)
    {}
    explicit QuestionAnswers(qint64 id,
                      const QList<qint64> &answersIds) :
        id(nextId(id)),
        answersIds(answersIds)
    {}

    QJsonObject toJSON() const override
    {
        return QJsonObject
            {
                {"id", id},
                {"answersIds", toJSONArray(answersIds)}
            };
    }

    bool update(const QJsonObject &json) override
    {
        if(!json.contains("answersIds"))
            return false;

        auto converter = [](QJsonValueConstRef json){ return json.toInteger(); };
        answersIds = fromJSONArray<qint64>(json.value("answersIds").toArray(), converter);

        return true;
    }

    void updateFields(const QJsonObject &json) override
    {
        if(json.contains("answersIds"))
        {
            auto converter = [](QJsonValueConstRef json){ return json.toInteger(); };
            answersIds = fromJSONArray<qint64>(json.value("answersIds").toArray(), converter);
        }
    }

private:
    static qint64 nextId(qint64 id = 0)
    {
        static auto lastId = qint64{1};

        if(id)
            lastId = id;
        return lastId++;
    }
};

struct QuestionAnswersFactory : public FactoryFromJSON<QuestionAnswers>
{
    std::optional<QuestionAnswers> fromJSON(const QJsonObject &json) const override
    {
        if(!json.contains("answersIds"))
            return std::nullopt;

        auto converter = [](QJsonValueConstRef json){ return json.toInteger(); };
        if(json.contains("id"))
            return QuestionAnswers
                (
                    json.value("id").toInteger(),
                    fromJSONArray<qint64>(json.value("answersIds").toArray(), converter)
                    );
        return QuestionAnswers
            (
                fromJSONArray<qint64>(json.value("answersIds").toArray(), converter)
                );
    }
};

//
struct SessionEntry : public JSONable
{
    qint64 id;
    std::optional<QUuid> token;

    /*
    explicit SessionEntry() :
        id(-1)
    {}*/ //TODO
    explicit SessionEntry() :
        id(nextId())
    {}

    void startSession()
    {
        token = generateToken();
    }

    void endSession()
    {
        token = std::nullopt;
    }

    QJsonObject toJSON() const override
    {
        return token    ? QJsonObject
                   {
                       {"id", id},
                       {"token", token->toString(QUuid::StringFormat::WithoutBraces)}
                   }
                     : QJsonObject{};
    }

    bool operator==(const QString &other) const
    {
        return token.has_value() && (token.value() == QUuid::fromString(other)); //TODOREAD
    }

private:

    QUuid generateToken()
    {
        return QUuid::createUuid();
    }

    static qint64 nextId(qint64 id = 0)
    {
        static auto lastId = qint64{1};

        if(id)
            lastId = id;
        return lastId++;
    }
};

struct SessionEntryFactory : public FactoryFromJSON<SessionEntry>
{
    std::optional<SessionEntry> fromJSON(const QJsonObject &json) const override
    {
        return SessionEntry(); //TODO AUTH?
    }
};

struct ClientSessionEntry : public SessionEntry
{
    void setQuestions(const QList<Question> &questions, const QList<QList<qint64>>& rightAnswers)
    {
        m_questions = questions;
        m_rightAnswers = rightAnswers;
    }

    std::optional<Question> getNextQuestion()
    {
        if(m_index >= m_questions.size())
            return std::nullopt;

        return m_questions[m_index++];
    }

    void addAnswer(qint64 anwserId)
    {
        m_userAnswers.append(anwserId);
    }

    qint64 getQuestionNumber()
    {
        return m_index + 1;
    }

    qint64 getScore()
    {
        auto result = qint64{0};
        for(auto i = 0; i < QUESTIONS_NUMBER; i++)
        {
            if(i>=m_userAnswers.size())
                return -1;

            if(m_rightAnswers[i].contains(m_userAnswers[i]))
                result++;
        }

        return result;
    }

    //server only!
private:

    QList<qint64> m_userAnswers;

    QList<QList<qint64>> m_rightAnswers;
    QList<Question> m_questions;
    qint64 m_index{0};
};

struct ClientSessionEntryFactory : public FactoryFromJSON<ClientSessionEntry>
{
    std::optional<ClientSessionEntry> fromJSON(const QJsonObject &json) const override
    {
        return ClientSessionEntry(); //TODO AUTH?
    }
};

template<typename K = qint64, typename T = void>
class IdMap : public QMap<K, T>
{
public:
    IdMap() = default;
    explicit IdMap(const FactoryFromJSON<T> &factory, const QJsonArray &array) : QMap<K, T>()
    {
        for(const auto &json: array)
        {
            if(json.isObject())
            {
                const auto optional = factory.fromJSON(json.toObject());
                if(optional.has_value())
                    QMap<K, T>::insert(optional.value().id, optional.value());
            }
        }
    }
};

template<typename T>
class PaginatedData : public JSONable
{
public:

    static constexpr qsizetype DEFAULT_PAGE = 1;
    static constexpr qsizetype DEFAULT_PAGE_SIZE = 8;

    explicit PaginatedData(const T &container, qsizetype page = DEFAULT_PAGE, qsizetype size = DEFAULT_PAGE_SIZE)
    {
        const auto containerSize = container.size();
        const auto pageIndex = page - 1;
        const auto pageSize = qMin(size, containerSize);
        const auto totalPages = (containerSize % pageSize) == 0
                                    ? (containerSize / pageSize)
                                    : (containerSize / pageSize) + 1;

        m_valid = containerSize > (pageIndex * pageSize);

        if(!m_valid)
        {
            m_json = QJsonObject{};
            return;
        }

        auto data = QJsonArray{};
        auto iterator = container.begin();
        std::advance(iterator, std::min(pageIndex * pageSize, containerSize)); //TODO
        for(qsizetype i = 0; i < pageSize && iterator != container.end(); ++i, ++iterator)
            data.push_back(iterator->toJSON());

        m_json = QJsonObject
            {
                {"page", pageIndex + 1},
                {"per_page", pageSize},
                {"total", containerSize},
                {"total_pages", totalPages},
                {"data", data}
            };
    }

    QJsonObject toJSON() const
    {
        return m_json;
    }

    constexpr bool isValid() const
    {
        return m_valid;
    }

private:

    QJsonObject m_json;
    bool m_valid;
};

#endif // STRUCTS_HPP
