#pragma once

#include "GalleryStudioMesh.h"

namespace GalleryRelic
{
	enum EPart : uint8 { Frame, Core, Emitter, Fin, Grip, PartCount };

	// Each section keeps the same rest-space coordinates for picking, swapping
	// and peeling apart. Center is a presentation anchor on the -X face.
	void Build(GalleryStudio::FSurface& Surface, EPart Part, int32 Variant);
	FVector Center(EPart Part);
	FVector Offset(EPart Part);
}
