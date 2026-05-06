#ifndef RESTAPI_HPP
#define RESTAPI_HPP

#include<QFuture>
#include<QtConcurrentRun>
#include<QHttpHeaders>

#include"APIUtility.hpp"

template<typename K = qint64, typename T = void, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
class CRUDAPI
{

public:

    explicit CRUDAPI(const IdMap<K, T> &data, std::unique_ptr<FactoryFromJSON<T>> factory) :
        m_data(data),
        m_factory(std::move(factory))
    {}

    //ADMIN BASIC
    //READ ALL
    QFuture<QHttpServerResponse> getPaginatedDataList(const QHttpServerRequest &request) const
    {
        using PaginatedDataType = PaginatedData<IdMap<K, T>>;
        auto optionalPage = std::optional<qsizetype>{};
        auto optionalPerPage = std::optional<qsizetype>{};
        auto optionalDelay = std::optional<qint64>{};

        if(request.query().hasQueryItem("page"))
            optionalPage = request.query().queryItemValue("page").toLongLong();
        if(request.query().hasQueryItem("per_page"))
            optionalPerPage = request.query().queryItemValue("per_page").toLongLong();
        if(request.query().hasQueryItem("delay"))
            optionalDelay = request.query().queryItemValue("delay").toLongLong();

        if( (optionalPage.has_value() && optionalPage.value() < 1) || (optionalPerPage.has_value() && optionalPerPage.value() < 1))
        {
            return QtConcurrent::run
                (
                [](){ return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);}
                );
        }

        auto paginatedData = PaginatedDataType
        {
            m_data, optionalPage
                ?   optionalPage.value() : PaginatedDataType::DEFAULT_PAGE,
                    optionalPerPage
                ?   optionalPerPage.value() : PaginatedDataType::DEFAULT_PAGE_SIZE
        };

        return QtConcurrent::run
            (
            [paginatedData = std::move(paginatedData), optionalDelay]()
                {
                    if(optionalDelay.has_value())
                        QThread::sleep(optionalDelay.value());
                    return paginatedData.isValid()
                        ? QHttpServerResponse(paginatedData.toJSON())
                        : QHttpServerResponse(QHttpServerResponder::StatusCode::NoContent);
                }
            );
    }

    QFuture<QHttpServerResponse> getDataList(const QHttpServerRequest &request) const
    {
        auto optionalDelay = std::optional<qint64>{};

        if(request.query().hasQueryItem("delay"))
            optionalDelay = request.query().queryItemValue("delay").toLongLong();

        const auto &dataJson = toJSONArrayJSONable(m_data.values());
        return QtConcurrent::run
            (
                [dataJson, optionalDelay]()
                {
                    if(optionalDelay.has_value())
                        QThread::sleep(optionalDelay.value());
                    return QHttpServerResponse(dataJson);
                }
                );
    }

    //READ
    QHttpServerResponse getItem(K itemId) const
    {
        const auto item = m_data.find(itemId);
        return item != m_data.end()
            ? QHttpServerResponse(item.value().toJSON())
            : QHttpServerResponse(QHttpServerResponder::StatusCode::NoContent);

    }

    //CREATE
    QHttpServerResponse postItem(const QHttpServerRequest &request)
    {
        const auto optionalJson = byteArrayToJSONObject(request.body());
        if(!optionalJson.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        const auto optionalItem = m_factory->fromJSON(optionalJson.value());
        if(!optionalItem.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        if(m_data.contains(optionalItem.value().id))
            return QHttpServerResponse(QHttpServerResponder::StatusCode::AlreadyReported);

        const auto entry = m_data.insert(optionalItem.value().id, optionalItem.value());
        return QHttpServerResponse(entry.value().toJSON(), QHttpServerResponder::StatusCode::Created);
    }

    //UPDATE
    QHttpServerResponse putItem(K itemId, const QHttpServerRequest &request)
    {
        const auto optionalJson = byteArrayToJSONObject(request.body());
        if(!optionalJson.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        auto item = m_data.find(itemId);
        if(item == m_data.end())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::NoContent);
        if(!item.value().update(optionalJson.value()))
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        return QHttpServerResponse(item.value().toJSON());
    }

    QHttpServerResponse putItemFields(K itemId, const QHttpServerRequest &request)
    {
        const auto optionalJson = byteArrayToJSONObject(request.body());
        if(!optionalJson.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        auto item = m_data.find(itemId);
        if(item == m_data.end())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::NoContent);
        item.value().updateFields(optionalJson.value());

        return QHttpServerResponse(item.value().toJSON());
    }

    //DELETE
    QHttpServerResponse deleteItem(K itemId)
    {
        if(!m_data.remove(itemId))
            return QHttpServerResponse(QHttpServerResponder::StatusCode::NoContent);
        return QHttpServerResponse(QHttpServerResponder::StatusCode::Ok);
    }

    //CLIENT
    //QUIZ RELATED
    QHttpServerResponse getItemFromParameters(const QHttpServerRequest &request, const T& item) const
    {
        return QHttpServerResponse(item.toJSON());
    }

private:

    IdMap<K, T> m_data;
    std::unique_ptr<FactoryFromJSON<T>> m_factory;
};
template<typename K = qint64, typename E = SessionEntry, typename = enable_if_t<std::is_base_of_v<SessionEntry, E>>>
class SessionAPI
{
public:

    explicit SessionAPI(const IdMap<K, E> &sessions, std::unique_ptr<FactoryFromJSON<E>> factory) :
        m_sessions(sessions),
        m_factory(std::move(factory))
    {}

    QHttpServerResponse registerSession(const QHttpServerRequest &request) //Start Game
    {
        const auto optionalJson = byteArrayToJSONObject(request.body());
        if(!optionalJson.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
        const auto optionalItem = m_factory->fromJSON(optionalJson.value());
        if(!optionalItem.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
        //????
        if(!optionalJson.value().contains("categories") || !optionalJson.value().value("categories").isArray())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        const auto session = m_sessions.insert(optionalItem.value().id, optionalItem.value());
        session.value().startSession();
        return QHttpServerResponse(QJsonObject{ {"token", session.value().token->toString(QUuid::StringFormat::WithoutBraces)} });
    }

    QHttpServerResponse registerSession(const QHttpServerRequest &request, K& session_key)
    {
        const auto optionalJson = byteArrayToJSONObject(request.body());
        if(!optionalJson.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
        const auto optionalItem = m_factory->fromJSON(optionalJson.value());
        if(!optionalItem.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
        //????
        if(!optionalJson.value().contains("categories") || !optionalJson.value().value("categories").isArray())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        const auto session = m_sessions.insert(optionalItem.value().id, optionalItem.value());
        session.value().startSession();
        session_key = session.key();
        return QHttpServerResponse(QJsonObject{ {"token", session.value().token->toString(QUuid::StringFormat::WithoutBraces)} });
    }

    bool authorize(const QHttpServerRequest &request) const
    {
        auto token = getTokenFromRequest(request);
        if(!token.has_value())
            return false;

        for(const auto &session_kvp: m_sessions.asKeyValueRange())
        {
            if(token.value() == session_kvp.second.token->toString(QUuid::StringFormat::WithoutBraces))
            {
                return true;
            }
        }

        return false;
    }

    bool authorize(const QHttpServerRequest &request, K& session_key) const
    {
        auto token = getTokenFromRequest(request);
        if(!token.has_value())
            return false;

        for(const auto &session_kvp: m_sessions.asKeyValueRange())
        {
            if(token.value() == session_kvp.second.token->toString(QUuid::StringFormat::WithoutBraces))
            {
                session_key= {session_kvp.first};
                return true;
            }
        }

        return false;
    }

    //todo
    IdMap<K, E>& getSessionsReference()
    {
        return m_sessions;
    }

private:

    IdMap<K, E> m_sessions;
    std::unique_ptr<FactoryFromJSON<E>> m_factory;
};

#endif // RESTAPI_HPP

/*
    QHttpServerResponse registerSession(const QHttpServerRequest &request)
    {
        const auto optionalJson = byteArrayToJSONObject(request.body());
        if(!optionalJson.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
        const auto optionalItem = m_factory->fromJSON(optionalJson.value());
        if(!optionalItem.has_value())
            return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

        const auto session = m_sessions.insert(optionalItem.value().id, optionalItem.value());
        session.value().startSession();
        return QHttpServerResponse(session.value().toJSON());
    }
    */
/*
    bool authorize(const QHttpServerRequest &request) const
    {
        const auto optionalToken = getTokenFromRequest(request);
        if(!optionalToken.has_value())
            return false;

        const auto optionalSession = std::find(m_sessions.begin(), m_sessions.end(), optionalToken.value());
        return optionalSession != m_sessions.end() && optionalSession.value() == optionalToken.value();
    }
*/
