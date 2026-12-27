include "../Tools/Premake5/premakeDefines.lua"

project "Utils"
	kind "SharedLib"
	language "C++"
	staticruntime "off"

	SetupProject("Utils")

	LinkDependency("pugixml")
	LinkDependency("RTTR")

	includedirs
	{
		"%{wks.location}/Core",
		"%{wks.location}/Physics",
		"%{wks.location}/%{IncludeDir.fmt}",
		"%{wks.location}/%{IncludeDir.GLM}",
		"%{wks.location}/%{IncludeDir.slot_map}",
	}

	filter "system:windows"
		systemversion "latest"
		CopyToSandbox()
	filter {}

	usage "PUBLIC"
		uses{"DULib"}