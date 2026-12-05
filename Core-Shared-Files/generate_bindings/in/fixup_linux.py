# fixup.py plus the Itanium (GCC/Linux) differences of the v2.7.3.0 engine; see .claude/plans/phase-4.md.
import os
from generate_bindings import FieldType, TypeRefSourceType, defineTypeRef, runModule

def fixup(mainState):

	runModule(mainState, os.path.join(os.path.dirname(__file__), "fixup.py"), "fixup")

	# The Direct3D 9 renderer is Windows-only; the Linux engine renders with OpenGL only.
	mainState.globalGroup.removeFieldByName(mainState, "d3d")
	for name in (mainState.resolveAlias("d3d_t"), "texture_t_DX", "d3dvertex_t"):
		mainState.removeGroup(name)

	for group in list(mainState.groups):

		# MSVC has one scalar deleting destructor slot; Itanium has the complete (D1) then the deleting (D0) destructor.
		destruct = group.getField("Destruct") if group.name and group.name.endswith("_vtbl") else None
		if destruct != None and destruct.type == FieldType.FUNCTION:
			destruct.parameters = [] # fixup.py adds MSVC's `unsigned int` flags
			deleting = destruct.shallowCopy()
			deleting.functionName = "DeletingDestruct"
			group.addField(deleting, insertI=destruct.listI + 1)

		# MSVC's long is 32-bit: the engine returns/takes an int (GetAtOffset ends in `mov eax, ...`). Only functions
		# called through an engine pointer; EEex's own $external_implementation and fake-constructor bodies keep long.
		for impl in group.functionImplementations:
			if impl.body or impl.externalImplementation or impl.isFakeConstructor:
				continue
			if isPlainLong(impl.returnType):
				impl.returnType = defineTypeRef(mainState, group, "int", TypeRefSourceType.FUNCTION_RETURN, debugLine="fixup_linux")
			for parameter in impl.parameters:
				if isPlainLong(parameter.type):
					parameter.type = defineTypeRef(mainState, group, "int", TypeRefSourceType.FUNCTION_PARAMETER, debugLine="fixup_linux")

	# The Linux engine packs its file-format resources: their members follow CRes's data at 0x52 (CResItem::CResItem).
	for name in ("CResArea", "CResCHR", "CResCRE", "CResDLG", "CResEffect", "CResGame", "CResItem", "CResSpell",
		"CResStore", "CResUI", "CResWED", "CResWorldMap"):
		if group := mainState.tryGetGroup(name):
			group.pack = 1

	# MSVC's CGameAIBase vtable has ClearActions before UpdateTarget/AddAction/AddEffect; GCC's has it after them.
	vtbl = mainState.tryGetGroup("CGameAIBase_vtbl")
	clearActions = vtbl.getField("ClearActions")
	vtbl.removeField(mainState, clearActions)
	vtbl.addField(clearActions, insertI=vtbl.getField("AddEffect").listI + 1)

	# MSVC returns these through a pointer after `this`; SysV returns the 8-byte, trivially copyable CPoint in rax, and
	# passes the CAIObjectType pointer before `this`. The originals keep their MSVC shape (Lua and C++ callers pass the
	# result pointer) and forward to manual_types_linux.txt's *_SysV pointers.
	for groupName, name, call in (
		("CInfinity", "ScreenToViewport", "*pResult = ScreenToViewport_SysV(pScreen);"),
		("CInfinity", "ScreenToWorld", "*pResult = ScreenToWorld_SysV(pScreen);"),
		("CSearchBitmap", "GetNearestOpenSquare", "*pResult = GetNearestOpenSquare_SysV(cPoint, terrainTable, snapshotPersonalSpace, facing);"),
		("CAIScriptFile", "ParseObjectType", "ParseObjectType_SysV(result, this, input);"),
	):
		impl = setBody(mainState, groupName, name, call)
		impl.body.insert(2, f"\t\treturn {impl.parameters[0].name};")

	# Inlined in the Linux build, so no symbol: the engine's definition.
	# shortcut: the other 11 inlined functions (phase-4.md "As built") stay missing; port them when EEex's Lua needs them
	setBody(mainState, "CGameSprite", "GetActiveStats", "return m_bAllowEffectListCall ? &m_derivedStats : &m_tempStats;")

def setBody(mainState, groupName, name, line):
	impl = next(impl for impl in mainState.tryGetGroup(groupName).functionImplementations if impl.name == name)
	impl.noBody = False
	impl.body = ["\t{", f"\t\t{line}", "\t}"]
	return impl

def isPlainLong(typeRef):
	return typeRef != None and typeRef.getName() == "long" and not typeRef.long and typeRef.pointerLevel == 0
