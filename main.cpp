#include "mainwindow.h"

#include <QApplication>

#include"APISetup.hpp"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;

    auto categoryFactory = std::make_unique<CategoryFactory>();
    auto categories = tryLoadFromFile<qint64, Category>(*categoryFactory, ":/assets/categories.json");//
    auto categoriesApi = CRUDAPI<qint64, Category>{std::move(categories), std::move(categoryFactory)};

    auto questionFactory = std::make_unique<QuestionFactory>();
    auto questions = tryLoadFromFile<qint64, Question>(*questionFactory, ":/assets/questions.json");//
    auto questionsApi = CRUDAPI<qint64, Question>{std::move(questions), std::move(questionFactory)};

    auto questionsByCategories = mapQuestionsByCategory(categories, questions);
    qDebug() << questionsByCategories.size();

    auto questionsAnswersFactory = std::make_unique<QuestionAnswersFactory>();
    auto questionsAnswers = tryLoadFromFile<qint64, QuestionAnswers>(*questionsAnswersFactory, ":/assets/questionsAnswers.json");//

    //
    auto sessionFactory = std::make_unique<SessionEntryFactory>();
    auto sessions = tryLoadFromFile<qint64, SessionEntry>(*sessionFactory, ":/assets/sessions.json");//
    auto sessionsApi = SessionAPI<qint64>{std::move(sessions), std::move(sessionFactory)};

    auto clientSessionFactory = std::make_unique<ClientSessionEntryFactory>();
    auto clientSessions = tryLoadFromFile<qint64, ClientSessionEntry>(*clientSessionFactory, ":/assets/sessions.json");//TODO
    auto clientSessionsApi = SessionAPI<qint64, ClientSessionEntry>{std::move(clientSessions), std::move(clientSessionFactory)};

    auto httpServer = QHttpServer{};
    httpServer.route
        (
            "/", []()
            {
                return "RestAPI server";
            }
        );

    //addCRUDRoutes(httpServer, "/api/categories/", categoriesApi, sessionsApi);
    //addCRUDRoutes(httpServer, "/api/questions/", questionsApi, sessionsApi);
    addCategoryRoute(httpServer, "/api/categories/", categoriesApi, clientSessionsApi);
    addQuestionRoute(httpServer, "/api/questions/", questionsApi, clientSessionsApi);

    //sessions
    addClientRoute(httpServer, "/api/register/", categories, questions, questionsAnswers, clientSessionsApi);

    const auto port = httpServer.listen(QHostAddress::Any, PORT);
    if(!port)
    {
        //qcore translate todo
        qDebug() << "Server failed to start";
        return 0;
    }

    qDebug() << QString("Running on http://%1:").arg(HOST).append("%1/").arg(PORT);
    //
    emit w.log(QString("Running on http://%1:").arg(HOST).append("%1/").arg(PORT));

    w.show();
    return a.exec();
}
