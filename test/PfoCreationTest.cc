/**
 *  @file   LCContent/test/PfoCreationTest.cc
 *
 *  @brief  Test of the creation of pfos from tracks which are associated with the same cluster
 *
 *  $Log: $
 */

#include "Api/PandoraApi.h"

#include "Objects/ParticleFlowObject.h"

#include "Pandora/Pandora.h"
#include "Pandora/PdgTable.h"
#include "Pandora/StatusCodes.h"

#include "Helpers/XmlHelper.h"

#include "Plugins/PseudoLayerPlugin.h"

#include "LCContent.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

using namespace pandora;

#define THROW_ON_FAILURE(operation) PANDORA_THROW_RESULT_IF(STATUS_CODE_SUCCESS, !=, operation)

namespace {

/// Layers of 10 mm along x, from x = 1000 mm
class PlanarPseudoLayerPlugin : public PseudoLayerPlugin {
public:
  unsigned int GetPseudoLayer(const CartesianVector& position) const {
    return 1 + static_cast<unsigned int>(std::max(0.f, (position.GetX() - 1000.f) / 10.f));
  }
  unsigned int GetPseudoLayerAtIp() const { return 1; }

private:
  StatusCode ReadSettings(const TiXmlHandle) { return STATUS_CODE_SUCCESS; }
};

const char* const SETTINGS = "<pandora>"
                             "  <algorithm type=\"ClusteringParent\">"
                             "    <algorithm type=\"ConeClustering\" description=\"ClusterFormation\"/>"
                             "    <ClusterListName>Clusters</ClusterListName>"
                             "    <ReplaceCurrentClusterList>true</ReplaceCurrentClusterList>"
                             "  </algorithm>"
                             "  <algorithm type=\"TrackClusterAssociation\"/>"
                             "  <algorithm type=\"PfoCreation\">"
                             "    <OutputPfoListName>Pfos</OutputPfoListName>"
                             "  </algorithm>"
                             "</pandora>";

/// A shower along the x axis, with 1 GeV in total
void CreateShower(const Pandora& pandoraInstance) {
  static int addresses[10];

  for (int iLayer = 0; iLayer < 10; ++iLayer) {
    PandoraApi::CaloHit::Parameters parameters;
    parameters.m_positionVector = CartesianVector(1005.f + 10.f * iLayer, 0.f, 0.f);
    parameters.m_expectedDirection = CartesianVector(1.f, 0.f, 0.f);
    parameters.m_cellNormalVector = CartesianVector(1.f, 0.f, 0.f);
    parameters.m_cellGeometry = RECTANGULAR;
    parameters.m_cellSize0 = 10.f;
    parameters.m_cellSize1 = 10.f;
    parameters.m_cellThickness = 10.f;
    parameters.m_nCellRadiationLengths = 1.f;
    parameters.m_nCellInteractionLengths = 0.1f;
    parameters.m_time = 0.f;
    parameters.m_inputEnergy = 0.1f;
    parameters.m_mipEquivalentEnergy = 10.f;
    parameters.m_electromagneticEnergy = 0.1f;
    parameters.m_hadronicEnergy = 0.1f;
    parameters.m_isDigital = false;
    parameters.m_hitType = ECAL;
    parameters.m_hitRegion = BARREL;
    parameters.m_layer = iLayer;
    parameters.m_isInOuterSamplingLayer = false;
    parameters.m_pParentAddress = &addresses[iLayer];
    THROW_ON_FAILURE(PandoraApi::CaloHit::Create(pandoraInstance, parameters));
  }
}

/// A track along the x axis, at a distance y from it
void CreateTrack(const Pandora& pandoraInstance, const float momentum, const float y) {
  static int addresses[10], nTracks(0);
  const CartesianVector momentumVector(momentum, 0.f, 0.f);

  PandoraApi::Track::Parameters parameters;
  parameters.m_d0 = 0.f;
  parameters.m_z0 = 0.f;
  parameters.m_particleId = PI_PLUS;
  parameters.m_charge = 1;
  parameters.m_mass = 0.13957f;
  parameters.m_momentumAtDca = momentumVector;
  parameters.m_trackStateAtStart = TrackState(CartesianVector(0.f, y, 0.f), momentumVector);
  parameters.m_trackStateAtEnd = TrackState(CartesianVector(900.f, y, 0.f), momentumVector);
  parameters.m_trackStateAtCalorimeter = TrackState(CartesianVector(1000.f, y, 0.f), momentumVector);
  parameters.m_timeAtCalorimeter = 0.f;
  parameters.m_reachesCalorimeter = true;
  parameters.m_isProjectedToEndCap = false;
  parameters.m_canFormPfo = true;
  parameters.m_canFormClusterlessPfo = true;
  parameters.m_pParentAddress = &addresses[nTracks++];
  THROW_ON_FAILURE(PandoraApi::Track::Create(pandoraInstance, parameters));
}

/// Check the numbers of pfos, tracks and clusters in an event with one shower
bool Check(const Pandora& pandoraInstance, const std::string& name, const unsigned int nTracksExpected) {
  THROW_ON_FAILURE(PandoraApi::ProcessEvent(pandoraInstance));

  const PfoList* pPfoList(nullptr);
  THROW_ON_FAILURE(PandoraApi::GetCurrentPfoList(pandoraInstance, pPfoList));

  unsigned int nTracks(0), nClusters(0);

  for (const ParticleFlowObject* const pPfo : *pPfoList) {
    nTracks += pPfo->GetTrackList().size();
    nClusters += pPfo->GetClusterList().size();
  }

  const unsigned int nPfosExpected(std::max(1u, nTracksExpected));
  const bool isSuccess((nPfosExpected == pPfoList->size()) && (nTracksExpected == nTracks) && (1 == nClusters));
  std::cout << "PfoCreationTest: " << name << ": " << pPfoList->size() << " pfos with " << nTracks << " tracks and "
            << nClusters << " clusters, " << (isSuccess ? "as expected" : "FAILED") << std::endl;

  THROW_ON_FAILURE(PandoraApi::Reset(pandoraInstance));
  return isSuccess;
}

} // namespace

int main() {
  const std::string settingsFile("PfoCreationTest.xml");
  std::ofstream(settingsFile.c_str()) << SETTINGS;
  bool isSuccess(true);

  try {
    const Pandora pandoraInstance;
    THROW_ON_FAILURE(LCContent::RegisterAlgorithms(pandoraInstance));
    THROW_ON_FAILURE(PandoraApi::SetPseudoLayerPlugin(pandoraInstance, new PlanarPseudoLayerPlugin));
    THROW_ON_FAILURE(PandoraApi::ReadSettings(pandoraInstance, settingsFile));

    CreateShower(pandoraInstance);
    isSuccess &= Check(pandoraInstance, "no track", 0);

    CreateShower(pandoraInstance);
    CreateTrack(pandoraInstance, 1.f, 0.f);
    isSuccess &= Check(pandoraInstance, "one track", 1);

    CreateShower(pandoraInstance);
    CreateTrack(pandoraInstance, 1.f, 0.f);
    CreateTrack(pandoraInstance, 0.8f, 2.f);
    isSuccess &= Check(pandoraInstance, "two tracks with the same cluster", 2);
  } catch (const StatusCodeException& statusCodeException) {
    std::cerr << "PfoCreationTest: pandora exception, " << statusCodeException.ToString() << std::endl;
    isSuccess = false;
  }

  std::remove(settingsFile.c_str());
  return isSuccess ? 0 : 1;
}
