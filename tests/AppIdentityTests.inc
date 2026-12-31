#include "core/AppIdentity.h"

TEST (app_identity_product_name)
{
    CHECK (lynx::appidentity::name == "DhunZilla");
}

TEST (app_identity_based_on_notice)
{
    CHECK (lynx::appidentity::basedOn == "DhunZilla is based on LYNX SHARE (AGPL-3.0)");
}

TEST (app_identity_title_with_version)
{
    CHECK (lynx::appidentity::windowTitle ("0.1.35.1") == "DhunZilla 0.1.35.1");
}

TEST (app_identity_title_with_version_and_project)
{
    CHECK (lynx::appidentity::windowTitle ("0.1.35.1", "Song") == "DhunZilla 0.1.35.1 - Song");
}

TEST (app_identity_empty_version_and_project_fields)
{
    CHECK (lynx::appidentity::windowTitle ("", "") == "DhunZilla");
    CHECK (lynx::appidentity::windowTitle ("1.2", "") == "DhunZilla 1.2");
    CHECK (lynx::appidentity::windowTitle ("", "Song") == "DhunZilla - Song");
}

TEST (app_identity_whitespace_is_preserved)
{
    CHECK (lynx::appidentity::windowTitle (" 1.2", "Song ") == "DhunZilla  1.2 - Song ");
}

TEST (app_identity_utf8_project_name)
{
    CHECK (lynx::appidentity::windowTitle ("1.2", "Caf\xc3\xa9") == "DhunZilla 1.2 - Caf\xc3\xa9");
}

TEST (app_identity_repeated_calls_with_unequal_values)
{
    CHECK (lynx::appidentity::windowTitle ("1.2", "Song") == "DhunZilla 1.2 - Song");
    CHECK (lynx::appidentity::windowTitle ("2.3", "Other") == "DhunZilla 2.3 - Other");
    CHECK (lynx::appidentity::windowTitle ("1.2", "Song") == "DhunZilla 1.2 - Song");
}
