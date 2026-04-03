// src/shared/models/project_model.h
#pragma once
#include <QString>
#include <QDateTime>
#include <QJsonObject>

namespace BB {
struct Project {
    QString  id;
    QString  name;
    QString  client;
    QString  status = "ACTIVE";
    double   budget = 0.0;
    QDateTime createdAt;
    QDateTime updatedAt;
    QJsonObject toJson() const {
        return QJsonObject{{"_id",id},{"name",name},{"client",client},
            {"status",status},{"budget",budget},
            {"created_at",createdAt.toString(Qt::ISODate)},
            {"updated_at",updatedAt.toString(Qt::ISODate)}};
    }
    static Project fromJson(const QJsonObject& o) {
        Project p;
        p.id=o["_id"].toString(); p.name=o["name"].toString();
        p.client=o["client"].toString(); p.status=o["status"].toString("ACTIVE");
        p.budget=o["budget"].toDouble();
        return p;
    }
};
struct Sequence {
    QString id, projectId, code, description;
    QJsonObject toJson() const {
        return QJsonObject{{"_id",id},{"project_id",projectId},
            {"code",code},{"description",description}};
    }
};
struct Artist {
    QString id, name, email, role, department;
    bool active = true;
    QJsonObject toJson() const {
        return QJsonObject{{"_id",id},{"name",name},{"email",email},
            {"role",role},{"department",department},{"active",active}};
    }
};
} // namespace BB
