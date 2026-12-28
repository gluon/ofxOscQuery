//
//  ofxOssiaServer.cpp
//  ofxOSSIA
//
//  Created by Pascal Baltazar in 04/2018
//
//

#include "ofxOscQueryServer.h"
#include "ofEvents.h"
#include "ofLog.h"

void ofxOscQueryServer::setup(ofParameterGroup& group, int localportOSC, int localPortWS, std::string localname)
{
    if (localportOSC != DEFAULT_OSC) OSCport = localportOSC;
    if (localPortWS  != DEFAULT_WS)   WSport = localPortWS;
    if (localname == "" && serverName == DEFAULT_NAME && group.getName() != "")
                               {serverName = group.getName();}
    else if (localname != "" ) {serverName = localname;}
    
    ofLogNotice("ofxOscQuery") << "server name: " << serverName;
    
    // set ports and name of the OSCQuery device
    device.setup(serverName, OSCport, WSport);
    nodes.emplace_back(device, group);
    
    // This will echo the controls from clients to the output
    device.set_echo(true);
    
    // Then build ossia tree up from the chosen parameterGroup
    buildTreeFrom(group, nodes.front());

    // Each frame, before the app's own update(), the values received are given to the ofParameters
    updateListener = ofEvents().update.newListener([this](ofEventArgs&){ update(); }, OF_EVENT_ORDER_BEFORE_APP);
}

template<typename DataValue>
bool ofxOscQueryServer::addParameter(ofAbstractParameter& param, ofxOssiaNode& node)
{
  if(param.valueType() != typeid(DataValue).name()) return false;
  // void: the class allowed to write it is not known here, and not needed to read it (as ofxGui does)
  if(param.isReadOnly()) nodes.emplace_back(node, param.castReadOnly<DataValue, void>());
  else nodes.emplace_back(node, param.cast<DataValue>());
  return true;
}

void ofxOscQueryServer::buildTreeFrom(ofParameterGroup& group, ofxOssiaNode& node)
{
  // Traverse all children recursively and create Nodes for each of them
  for(std::size_t i = 0; i < group.size(); i++){
    ofAbstractParameter& param = group.get(i);

    if(param.type() == typeid(ofParameterGroup).name()){
      nodes.emplace_back(node, group.getGroup(i));
      // the list keeps its elements in place while it grows
      buildTreeFrom(group.getGroup(i), nodes.back());
    }
    else if(!(addParameter<int>(param, node)
           || addParameter<float>(param, node)
           || addParameter<double>(param, node)
           || addParameter<bool>(param, node)
           || addParameter<glm::vec2>(param, node)
           || addParameter<glm::vec3>(param, node)
           || addParameter<glm::vec4>(param, node)
           || addParameter<ofVec2f>(param, node)
           || addParameter<ofVec3f>(param, node)
           || addParameter<ofVec4f>(param, node)
           || addParameter<ofColor>(param, node)
           || addParameter<ofFloatColor>(param, node)
           || addParameter<std::string>(param, node)))
      ofLogWarning("ofxOscQuery") << node.getPath() << param.getName() << ": not published, no support for its type "
                                  << param.valueType();
  }
}

void ofxOscQueryServer::update()
{
  for(auto& node : nodes) if(node.receive) node.receive();
}


ofxOssiaNode& ofxOscQueryServer::operator[](std::string targetPath)
{
  std::string tPath = targetPath;
  if (targetPath.back()!='/') tPath=tPath+'/';
  if (targetPath.front()!='/') tPath='/'+tPath;
  auto found = find_if(nodes.begin(), nodes.end(),
                       [&](ofxOssiaNode& n){return n.getPath()==tPath;});
  if (found!=nodes.end()) return *found;
  return getRootNode();
}

ofxOssiaNode& ofxOscQueryServer::operator[](ofAbstractParameter& targetParam)
{
  auto found = find_if(nodes.begin(), nodes.end(),
                       [&](ofxOssiaNode& n) {return (n.getParam()->isReferenceTo(targetParam));});
  if (found!=nodes.end()) return *found;
  return getRootNode();
}






