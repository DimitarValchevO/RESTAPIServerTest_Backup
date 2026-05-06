#ifndef APISETUP_HPP
#define APISETUP_HPP

#include"RestAPI.hpp"

#define SCHEME "htpp"
#define HOST "127.0.0.1"
#define PORT 12345

//ADMIN
template<typename K = qint64, typename T = void, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
void addCRUDRoutes(QHttpServer &httpServer, const QString &apiPath, CRUDAPI<K, T> &api, const SessionAPI<K> &sessionApi)
{
    //GET paginated data list
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api](const QHttpServerRequest &request) {return api.getPaginatedDataList(request);}
        );

    //GET single item
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api](K itemId) {return api.getItem(itemId);}
        );

    //POST
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Post,
            [&api, &sessionApi](const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.postItem(request);
            }
        );

    //PUT
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Put,
            [&api, &sessionApi](K itemId, const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.putItem(itemId, request);
            }
        );

    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Patch,
            [&api, &sessionApi](K itemId, const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.putItemFields(itemId, request);
            }
        );

    //DELETE
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Patch,
            [&api, &sessionApi](K itemId, const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.deleteItem(itemId);
            }
        );
}

template<typename K = qint64, typename T = Question, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
void addQuestionRoute(QHttpServer &httpServer, const QString &apiPath, CRUDAPI<K, T> &api, SessionAPI<K, ClientSessionEntry> &sessionApi)
{
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api, &sessionApi](const QHttpServerRequest &request)
            {
                auto session_key = K{};
                if(!sessionApi.authorize(request, session_key))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);

                auto &session = sessionApi.getSessionsReference()[session_key];
                qDebug() << session.token->toString(QUuid::StringFormat::WithoutBraces);

                if(session.getQuestionNumber() != 1)
                {
                    const auto optionalJson = byteArrayToJSONObject(request.body());
                    if(!optionalJson.has_value())
                        return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
                    //????
                    if(!optionalJson.value().contains("answer") || !optionalJson.value().value("answer").isDouble())
                        return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

                    auto answerId = optionalJson.value().value("answer").toInteger();
                    session.addAnswer(answerId);
                }

                auto questionOptional = session.getNextQuestion();
                if(!questionOptional.has_value())
                    return QHttpServerResponse(QJsonObject{{"score", session.getScore()}});

                return api.getItemFromParameters(request, questionOptional.value());
            }
        );
}

template<typename K = qint64, typename T = Category, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
void addCategoryRoute(QHttpServer &httpServer, const QString &apiPath, CRUDAPI<K, T> &api, SessionAPI<K, ClientSessionEntry> &sessionApi)
{
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api](K itemId) {return api.getItem(itemId);}
        );
    httpServer.route
        (
            QString("%1").arg(apiPath).append("all/"),
            QHttpServerRequest::Method::Get,
            [&api](const QHttpServerRequest &request) {return api.getDataList(request);}
        );
}

template<typename K = qint64>
void addClientRoute(QHttpServer &httpServer, const QString &apiPath, const IdMap<K, Category> &categories, const IdMap<K, Question> &questions, const IdMap<K, QuestionAnswers> &questionsAnswers, SessionAPI<K, ClientSessionEntry> &sessionApi)
{
    httpServer.route
        (
            QString("%1").arg(apiPath),//"/api/register/",
            QHttpServerRequest::Method::Post,
            [&sessionApi, &categories, &questions, &questionsAnswers](const QHttpServerRequest &request)
            {
                auto session_id = qint64{-1};
                auto response =  sessionApi.registerSession(request, session_id);

                if(response.statusCode() == QHttpServerResponse::StatusCode::BadRequest)
                    return response;

                const auto optionalJson = byteArrayToJSONObject(request.body());

                auto categoriesVariantList = optionalJson.value().value("categories").toArray().toVariantList();
                if(categoriesVariantList.isEmpty())
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);

                auto categoriesList = QList<qint64>{};
                for(auto &var: categoriesVariantList)
                {
                    categoriesList.append(var.toLongLong());
                }

                auto mappedQuestions = mapQuestionsByCategory(categories, questions);
                auto questions = generateQuestions(mappedQuestions, categoriesList);
                auto answers = QList<QList<qint64>>{};

                for(auto &q: questions)
                {
                    answers.append(questionsAnswers[q.id].answersIds);
                }

                sessionApi.getSessionsReference()[session_id].setQuestions(questions, answers);

                return response;
            }
            );
}

#endif // APISETUP_HPP

/*
#ifndef APISETUP_HPP
#define APISETUP_HPP

#include"RestAPI.hpp"

#define SCHEME "htpp"
#define HOST "127.0.0.1"
#define PORT 12345

//ADMIN
template<typename K = qint64, typename T = void, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
void addCRUDRoutes(QHttpServer &httpServer, const QString &apiPath, CRUDAPI<K, T> &api, const SessionAPI<K> &sessionApi)
{
    //GET paginated data list
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api](const QHttpServerRequest &request) {return api.getPaginatedDataList(request);}
        );

    //GET single item
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api](K itemId) {return api.getItem(itemId);}
        );

    //POST
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Post,
            [&api, &sessionApi](const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.postItem(request);
            }
        );

    //PUT
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Put,
            [&api, &sessionApi](K itemId, const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.putItem(itemId, request);
            }
        );

    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Patch,
            [&api, &sessionApi](K itemId, const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.putItemFields(itemId, request);
            }
        );

    //DELETE
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Patch,
            [&api, &sessionApi](K itemId, const QHttpServerRequest &request)
            {
                if(!sessionApi.authorize(request))
                    return QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                return api.deleteItem(itemId);
            }
        );
}

template<typename K = qint64, typename T = Question, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
void addQuestionRoute(QHttpServer &httpServer, const QString &apiPath, CRUDAPI<K, T> &api, SessionAPI<K, ClientSessionEntry> &sessionApi)
{
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api, &sessionApi](const QHttpServerRequest &request)
            {
                auto session_key = K{};
                if(!sessionApi.authorize(request, session_key))
                {
                    auto response = QHttpServerResponse(QHttpServerResponder::StatusCode::Unauthorized);
                    response.addHeader("Access-Control-Allow-Origin", "*");
                    return response;
                }


                auto &session = sessionApi.getSessionsReference()[session_key];
                qDebug() << session.token->toString(QUuid::StringFormat::WithoutBraces);

                if(session.getQuestionNumber() != 1)
                {
                    const auto optionalJson = byteArrayToJSONObject(request.body());
                    if(!optionalJson.has_value())
                    {
                        auto response =  QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
                        response.addHeader("Access-Control-Allow-Origin", "*");
                        return response;
                    }
                    //????
                    if(!optionalJson.value().contains("answer") || !optionalJson.value().value("answer").isDouble())
                    {
                        auto response =  QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
                        response.addHeader("Access-Control-Allow-Origin", "*");
                        return response;
                    }

                    auto answerId = optionalJson.value().value("answer").toInteger();
                    session.addAnswer(answerId);
                }

                auto questionOptional = session.getNextQuestion();
                if(!questionOptional.has_value())
                {
                    auto response = QHttpServerResponse(QJsonObject{{"score", session.getScore()}});
                    response.addHeader("Access-Control-Allow-Origin", "*");
                    return response;
                }

                auto response = api.getItemFromParameters(request, questionOptional.value());
                response.addHeader("Access-Control-Allow-Origin", "*");
                return response;
            }
        );
}

template<typename K = qint64, typename T = Category, typename = enable_if_t<std::conjunction_v<std::is_base_of<JSONable, T>, std::is_base_of<Updatable, T>>>>
void addCategoryRoute(QHttpServer &httpServer, const QString &apiPath, CRUDAPI<K, T> &api, SessionAPI<K, ClientSessionEntry> &sessionApi)
{
    httpServer.route
        (
            QString("%1").arg(apiPath),
            QHttpServerRequest::Method::Get,
            [&api](K itemId) {auto response = api.getItem(itemId); response.addHeader("Access-Control-Allow-Origin", "*"); return response;}
        );
    httpServer.route
        (
            QString("%1").arg(apiPath).append("all/"),
            QHttpServerRequest::Method::Get,//DEBUG
        [&api](const QHttpServerRequest &request) {auto response = api.getDataList(request).takeResult(); response.addHeader("Access-Control-Allow-Origin", "*"); qDebug()<<response.hasHeader("Access-Control-Allow-Origin"); return response;}
        );
}

template<typename K = qint64>
void addClientRoute(QHttpServer &httpServer, const QString &apiPath, const IdMap<K, Category> &categories, const IdMap<K, Question> &questions, const IdMap<K, QuestionAnswers> &questionsAnswers, SessionAPI<K, ClientSessionEntry> &sessionApi)
{
    httpServer.route
        (
            QString("%1").arg(apiPath),//"/api/register/",
            QHttpServerRequest::Method::Post,
            [&sessionApi, &categories, &questions, &questionsAnswers](const QHttpServerRequest &request)
            {
                auto session_id = qint64{-1};
                auto response =  sessionApi.registerSession(request, session_id);
                response.addHeader("Access-Control-Allow-Origin", "*");

                if(response.statusCode() == QHttpServerResponse::StatusCode::BadRequest)
                    return response;

                const auto optionalJson = byteArrayToJSONObject(request.body());

                auto categoriesVariantList = optionalJson.value().value("categories").toArray().toVariantList();
                if(categoriesVariantList.isEmpty())
                {
                    response =  QHttpServerResponse(QHttpServerResponder::StatusCode::BadRequest);
                    response.addHeader("Access-Control-Allow-Origin", "*");
                    return response;
                }

                auto categoriesList = QList<qint64>{};
                for(auto &var: categoriesVariantList)
                {
                    categoriesList.append(var.toLongLong());
                }

                auto mappedQuestions = mapQuestionsByCategory(categories, questions);
                auto questions = generateQuestions(mappedQuestions, categoriesList);
                auto answers = QList<QList<qint64>>{};

                for(auto &q: questions)
                {
                    answers.append(questionsAnswers[q.id].answersIds);
                }

                sessionApi.getSessionsReference()[session_id].setQuestions(questions, answers);

                return response;
            }
            );
}


#endif // APISETUP_HPP
*/

//NO_CORS TODO

