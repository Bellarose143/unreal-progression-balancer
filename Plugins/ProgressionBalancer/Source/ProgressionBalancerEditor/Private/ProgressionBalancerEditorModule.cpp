#include "CurveTool/SCurveToolWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

#define LOCTEXT_NAMESPACE "ProgressionBalancerEditor"

namespace
{
	const FName CurveToolTabName(TEXT("CurveTool"));

	TSharedRef<SDockTab> MakeCurveToolTab(const FSpawnTabArgs& Arguments)
	{
		return SNew(SDockTab)
			.TabRole(ETabRole::NomadTab)
			[
				SNew(SCurveToolWindow)
			];
	}
}

class FProgressionBalancerEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// Adds Curve Tool to the Tools menu
		FGlobalTabmanager::Get()->RegisterNomadTabSpawner(CurveToolTabName, FOnSpawnTab::CreateStatic(&MakeCurveToolTab))
			.SetDisplayName(LOCTEXT("CurveToolTitle", "Progression Balancer"))
			.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory());
	}

	virtual void ShutdownModule() override
	{
		if (FSlateApplication::IsInitialized())
		{
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(CurveToolTabName);
		}
	}
};

IMPLEMENT_MODULE(FProgressionBalancerEditorModule, ProgressionBalancerEditor);

#undef LOCTEXT_NAMESPACE
