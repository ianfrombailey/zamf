package com.flurry.android;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Dialog;
import android.app.ProgressDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.media.MediaPlayer;
import android.net.Uri;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.webkit.WebChromeClient;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.MediaController;
import android.widget.RelativeLayout;
import java.util.Collections;
import java.util.HashMap;
import java.util.Iterator;
import java.util.LinkedList;
import java.util.List;
import java.util.Map;

final class bn extends p implements DialogInterface.OnKeyListener, MediaPlayer.OnCompletionListener, MediaPlayer.OnErrorListener, MediaPlayer.OnPreparedListener, bm {
    private ProgressDialog B;
    private Context J;
    private FlurryAds Q;
    private aj cJ;
    private final String d;
    private int dA;
    private Dialog dB;
    private FrameLayout dC;
    private boolean dD;
    private boolean dE;
    private AlertDialog dF;
    private List<AdFrame> dG;
    private boolean dH;
    private Map<String, AdUnit> dI;
    private Map<String, cz> dJ;
    private Activity dK;
    private String dL;
    private List<String> dM;
    private View dh;
    private int di;
    private FrameLayout dk;
    private ce dt;
    private WebView du;
    private boolean dv;
    private WebViewClient dw;
    private WebChromeClient dx;
    private WebChromeClient.CustomViewCallback dy;
    private Dialog dz;

    static int a(bn bnVar, int i) {
        bnVar.di = i;
        return i;
    }

    static Dialog a(bn bnVar, Dialog dialog) {
        bnVar.dz = dialog;
        return dialog;
    }

    static View a(bn bnVar, View view) {
        bnVar.dh = view;
        return view;
    }

    static WebChromeClient.CustomViewCallback a(bn bnVar, WebChromeClient.CustomViewCallback customViewCallback) {
        bnVar.dy = customViewCallback;
        return customViewCallback;
    }

    static FrameLayout a(bn bnVar, FrameLayout frameLayout) {
        bnVar.dk = frameLayout;
        return frameLayout;
    }

    static AdUnit a(bn bnVar, String str) {
        return bnVar.v(str);
    }

    static String a(bn bnVar) {
        return bnVar.d;
    }

    static boolean a(bn bnVar, boolean z) {
        bnVar.dE = z;
        return z;
    }

    static WebView b(bn bnVar) {
        return bnVar.du;
    }

    static cz b(bn bnVar, String str) {
        return bnVar.u(str);
    }

    static boolean b(bn bnVar, boolean z) {
        bnVar.dD = z;
        return z;
    }

    static void c(bn bnVar) {
        if (bnVar.dv) {
            return;
        }
        String str = "{useCustomClose:false,isModal:false,width:undefined,height:undefined,placementType:\"" + (bnVar.ag() ? "interstitial" : "inline") + "\"}";
        StringBuilder sb = new StringBuilder();
        sb.append("javascript:");
        sb.append("(function() {");
        sb.append("var Hogan={};(function(Hogan,useArrayBuffer){Hogan.Template=function(renderFunc,text,compiler,options){this.r=renderFunc||this.r;this.c=compiler;this.options=options;this.text=text||\"\";this.buf=useArrayBuffer?[]:\"\"};Hogan.Template.prototype={r:function(context,partials,indent){return\"\"},v:hoganEscape,t:coerceToString,render:function render(context,partials,indent){return this.ri([context],partials||{},indent)},ri:function(context,partials,indent){return this.r(context,partials,indent)},rp:function(name,context,partials,indent){var partial=partials[name];if(!partial)return\"\";if(this.c&&typeof partial==\"string\")partial=this.c.compile(partial,this.options);return partial.ri(context,partials,indent)},rs:function(context,partials,section){var tail=context[context.length-1];if(!isArray(tail)){section(context,partials,this);return}for(var i=0;i<tail.length;i++){context.push(tail[i]);section(context,partials,this);context.pop()}},s:function(val,ctx,partials,inverted,start,end,tags){var pass;if(isArray(val)&&val.length===0)return false;if(typeof val==\"function\")val=this.ls(val,ctx,partials,inverted,start,end,tags);pass=val===\"\"||!!val;if(!inverted&&pass&&ctx)ctx.push(typeof val==\"object\"?val:ctx[ctx.length-1]);return pass},d:function(key,ctx,partials,returnFound){var names=key.split(\".\"),val=this.f(names[0],ctx,partials,returnFound),cx=null;if(key===\".\"&&isArray(ctx[ctx.length-2]))return ctx[ctx.length-1];for(var i=1;i<names.length;i++)if(val&&typeof val==\"object\"&&names[i]in val){cx=val;val=val[names[i]]}else val=\"\";if(returnFound&&!val)return false;if(!returnFound&&typeof val==\"function\"){ctx.push(cx);val=this.lv(val,ctx,partials);ctx.pop()}return val},f:function(key,ctx,partials,returnFound){var val=false,v=null,found=false;for(var i=ctx.length-1;i>=0;i--){v=ctx[i];if(v&&typeof v==\"object\"&&key in v){val=v[key];found=true;break}}if(!found)return returnFound?false:\"\";if(!returnFound&&typeof val==\"function\")val=this.lv(val,ctx,partials);return val},ho:function(val,cx,partials,text,tags){var compiler=this.c;var options=this.options;options.delimiters=tags;var t=val.call(cx,text,function(t){return compiler.compile(t,options).render(cx,partials)});this.b(compiler.compile(t.toString(),options).render(cx,partials));return false},b:useArrayBuffer?function(s){this.buf.push(s)}:function(s){this.buf+=s},fl:useArrayBuffer?function(){var r=this.buf.join(\"\");this.buf=[];return r}:function(){var r=this.buf;this.buf=\"\";return r},ls:function(val,ctx,partials,inverted,start,end,tags){var cx=ctx[ctx.length-1],t=null;if(!inverted&&this.c&&val.length>0)return this.ho(val,cx,partials,this.text.substring(start,end),tags);t=val.call(cx);if(typeof t==\"function\")if(inverted)return true;else if(this.c)return this.ho(t,cx,partials,this.text.substring(start,end),tags);return t},lv:function(val,ctx,partials){var cx=ctx[ctx.length-1];var result=val.call(cx);if(typeof result==\"function\")result=result.call(cx);result=coerceToString(result);if(this.c&&~result.indexOf(\"{{\"))return this.c.compile(result,this.options).render(cx,partials);return result}};var rAmp=/&/g,rLt=/</g,rGt=/>/g,rApos=/\\'/g,rQuot=/\\\"/g,hChars=/[&<>\\\"\\']/;function coerceToString(val){return String(val===null||val===undefined?\"\":val)}function hoganEscape(str){str=coerceToString(str);return hChars.test(str)?str.replace(rAmp,\"&amp;\").replace(rLt,\"&lt;\").replace(rGt,\"&gt;\").replace(rApos,\"&#39;\").replace(rQuot,\"&quot;\"):str}var isArray=Array.isArray||function(a){return Object.prototype.toString.call(a)===\"[object Array]\"}})(typeof exports!==\"undefined\"?exports:Hogan);(function(Hogan){var rIsWhitespace=/\\S/,rQuot=/\\\"/g,rNewline=/\\n/g,rCr=/\\r/g,rSlash=/\\\\/g,tagTypes={\"#\":1,\"^\":2,\"/\":3,\"!\":4,\">\":5,\"<\":6,\"=\":7,\"_v\":8,\"{\":9,\"&\":10};Hogan.scan=function scan(text,delimiters){var len=text.length,IN_TEXT=0,IN_TAG_TYPE=1,IN_TAG=2,state=IN_TEXT,tagType=null,tag=null,buf=\"\",tokens=[],seenTag=false,i=0,lineStart=0,otag=\"{{\",ctag=\"}}\";function addBuf(){if(buf.length>0){tokens.push(new String(buf));buf=\"\"}}function lineIsWhitespace(){var isAllWhitespace=true;for(var j=lineStart;j<tokens.length;j++){isAllWhitespace=tokens[j].tag&&tagTypes[tokens[j].tag]<tagTypes[\"_v\"]||!tokens[j].tag&&tokens[j].match(rIsWhitespace)===null;if(!isAllWhitespace)return false}return isAllWhitespace}function filterLine(haveSeenTag,noNewLine){addBuf();if(haveSeenTag&&lineIsWhitespace())for(var j=lineStart,next;j<tokens.length;j++){if(!tokens[j].tag){if((next=tokens[j+1])&&next.tag==\">\")next.indent=tokens[j].toString();tokens.splice(j,1)}}else if(!noNewLine)tokens.push({tag:\"\\n\"});seenTag=false;lineStart=tokens.length}function changeDelimiters(text,index){var close=\"=\"+ctag,closeIndex=text.indexOf(close,index),delimiters=trim(text.substring(text.indexOf(\"=\",index)+1,closeIndex)).split(\" \");otag=delimiters[0];ctag=delimiters[1];return closeIndex+close.length-1}if(delimiters){delimiters=delimiters.split(\" \");otag=delimiters[0];ctag=delimiters[1]}for(i=0;i<len;i++)if(state==IN_TEXT)if(tagChange(otag,text,i)){--i;addBuf();state=IN_TAG_TYPE}else if(text.charAt(i)==\"\\n\")filterLine(seenTag);else buf+=text.charAt(i);else if(state==IN_TAG_TYPE){i+=otag.length-1;tag=tagTypes[text.charAt(i+1)];tagType=tag?text.charAt(i+1):\"_v\";if(tagType==\"=\"){i=changeDelimiters(text,i);state=IN_TEXT}else{if(tag)i++;state=IN_TAG}seenTag=i}else if(tagChange(ctag,text,i)){tokens.push({tag:tagType,n:trim(buf),otag:otag,ctag:ctag,i:tagType==\"/\"?seenTag-ctag.length:i+otag.length});buf=\"\";i+=ctag.length-1;state=IN_TEXT;if(tagType==\"{\")if(ctag==\"}}\")i++;else cleanTripleStache(tokens[tokens.length-1])}else buf+=text.charAt(i);filterLine(seenTag,true);return tokens};function cleanTripleStache(token){if(token.n.substr(token.n.length-1)===\"}\")token.n=token.n.substring(0,token.n.length-1)}function trim(s){if(s.trim)return s.trim();return s.replace(/^\\s*|\\s*$/g,\"\")}function tagChange(tag,text,index){if(text.charAt(index)!=tag.charAt(0))return false;for(var i=1,l=tag.length;i<l;i++)if(text.charAt(index+i)!=tag.charAt(i))return false;return true}function buildTree(tokens,kind,stack,customTags){var instructions=[],opener=null,token=null;while(tokens.length>0){token=tokens.shift();if(token.tag==\"#\"||token.tag==\"^\"||isOpener(token,customTags)){stack.push(token);token.nodes=buildTree(tokens,token.tag,stack,customTags);instructions.push(token)}else if(token.tag==\"/\"){if(stack.length===0)throw new Error(\"Closing tag without opener: /\"+token.n);opener=stack.pop();if(token.n!=opener.n&&!isCloser(token.n,opener.n,customTags))throw new Error(\"Nesting error: \"+opener.n+\" vs. \"+token.n);opener.end=token.i;return instructions}else instructions.push(token)}if(stack.length>0)throw new Error(\"missing closing tag: \"+stack.pop().n);return instructions}function isOpener(token,tags){for(var i=0,l=tags.length;i<l;i++)if(tags[i].o==token.n){token.tag=\"#\";return true}}function isCloser(close,open,tags){for(var i=0,l=tags.length;i<l;i++)if(tags[i].c==close&&tags[i].o==open)return true}function writeCode(tree){return'var _=this;_.b(i=i||\"\");'+walk(tree)+\"return _.fl();\"}Hogan.generate=function(code,text,options){if(options.asString)return\"function(c,p,i){\"+code+\";}\";return new Hogan.Template(new Function(\"c\",\"p\",\"i\",code),text,Hogan,options)};function esc(s){return s.replace(rSlash,\"\\\\\\\\\").replace(rQuot,'\\\\\"').replace(rNewline,\"\\\\n\").replace(rCr,\"\\\\r\")}function chooseMethod(s){return~s.indexOf(\".\")?\"d\":\"f\"}function walk(tree){var code=\"\";for(var i=0,l=tree.length;i<l;i++){var tag=tree[i].tag;if(tag==\"#\")code+=section(tree[i].nodes,tree[i].n,chooseMethod(tree[i].n),tree[i].i,tree[i].end,tree[i].otag+\" \"+tree[i].ctag);else if(tag==\"^\")code+=invertedSection(tree[i].nodes,tree[i].n,chooseMethod(tree[i].n));else if(tag==\"<\"||tag==\">\")code+=partial(tree[i]);else if(tag==\"{\"||tag==\"&\")code+=tripleStache(tree[i].n,chooseMethod(tree[i].n));else if(tag==\"\\n\")code+=text('\"\\\\n\"'+(tree.length-1==i?\"\":\" + i\"));else if(tag==\"_v\")code+=variable(tree[i].n,chooseMethod(tree[i].n));else if(tag===undefined)code+=text('\"'+esc(tree[i])+'\"')}return code}function section(nodes,id,method,start,end,tags){return\"if(_.s(_.\"+method+'(\"'+esc(id)+'\",c,p,1),'+\"c,p,0,\"+start+\",\"+end+',\"'+tags+'\")){'+\"_.rs(c,p,\"+\"function(c,p,_){\"+walk(nodes)+\"});c.pop();}\"}function invertedSection(nodes,id,method){return\"if(!_.s(_.\"+method+'(\"'+esc(id)+'\",c,p,1),c,p,1,0,0,\"\")){'+walk(nodes)+\"};\"}function partial(tok){return'_.b(_.rp(\"'+esc(tok.n)+'\",c,p,\"'+(tok.indent||\"\")+'\"));'}function tripleStache(id,method){return\"_.b(_.t(_.\"+method+'(\"'+esc(id)+'\",c,p,0)));'}function variable(id,method){return\"_.b(_.v(_.\"+method+'(\"'+esc(id)+'\",c,p,0)));'}function text(id){return\"_.b(\"+id+\");\"}Hogan.parse=function(tokens,text,options){options=options||{};return buildTree(tokens,\"\",[],options.sectionTags||[])},Hogan.cache={};Hogan.compile=function(text,options){options=options||{};var key=text+\"||\"+!!options.asString;var t=this.cache[key];if(t)return t;t=this.generate(writeCode(this.parse(this.scan(text,options.delimiters),text,options)),text,options);return this.cache[key]=t}})(typeof exports!==\"undefined\"?exports:Hogan);");
        sb.append("var flurryBridgeCtor=function(w){var flurryadapter={};flurryadapter.flurryCallQueue=[];flurryadapter.flurryCallInProgress=false;flurryadapter.callComplete=function(cmd){if(this.flurryCallQueue.length==0){this.flurryCallInProgress=false;return}var adapterCall=this.flurryCallQueue.splice(0,1)[0];this.executeNativeCall(adapterCall);return\"OK\"};flurryadapter.executeCall=function(command){var adapterCall=\"flurry://flurrycall?event=\"+command;var value;for(var i=1;i<arguments.length;i+=2){value=arguments[i+1];if(value==null)continue;adapterCall+=\"&\"+arguments[i]+\"=\"+escape(value)}if(this.flurryCallInProgress)this.flurryCallQueue.push(adapterCall);else this.executeNativeCall(adapterCall)};flurryadapter.executeNativeCall=function(adapterCall){if(adapterCall.length==0)return;this.flurryCallInProgress=true;w.location=adapterCall};return flurryadapter};");
        sb.append("window.Hogan=Hogan;window.flurryadapter=flurryBridgeCtor(window);");
        if (bnVar.N == 0) {
            sb.append("var mraidCtor=function(flurryBridge,initState){var mraid={};var STATES=mraid.STATES={LOADING:\"loading\",UNKNOWN:\"unknown\",DEFAULT:\"default\",EXPANDED:\"expanded\",HIDDEN:\"hidden\"};var EVENTS=mraid.EVENTS={ASSETREADY:\"assetReady\",ASSETREMOVED:\"assetRemoved\",ASSETRETIRED:\"assetRetired\",INFO:\"info\",ERROR:\"error\",ORIENTATIONCHANGE:\"orientationChange\",READY:\"ready\",STATECHANGE:\"stateChange\",VIEWABLECHANGE:\"viewableChange\"};var listeners={};var currentState=STATES.LOADING;var expandProperties={width:initState.width,height:initState.height,isModal:initState.isModal,useCustomClose:false};var collapseProperties={};var placementType=initState.placementType;var disable=false;var closeId=\"flurry-mraid-default-close\";var imgUrl=\"http://flurry.cachefly.net/adSpaceStyles/images/bttn-close-bw.png\";var safeClose=function(){try{if(window.mraid)window.mraid.close();else if(window.flurryadapter)flurryadapter.executeCall(\"adWillClose\");else console.log(\"unable to close\")}catch(error){console.log(\"unable to close: \"+error)}};var makeDefaultClose=function(){var img=document.createElement(\"img\");img.src=imgUrl;img.id=closeId;img.style.position=\"absolute\";img.style.top=\"10px\";img.style.right=\"10px\";img.style.width=\"50px\";img.style.height=\"50px\";img.style.zIndex=1E4;return img};var updateDefaultClose=function(){if(!expandProperties.useCustomClose&&(placementType===\"interstitial\"||currentState===STATES.EXPANDED))addDefaultClose();else removeDefaultClose()};var addDefaultClose=function(){var closeButton=document.getElementById(closeId);if(!closeButton){closeButton=makeDefaultClose();document.body.appendChild(closeButton)}};var removeDefaultClose=function(){var closeButton=document.getElementById(closeId);if(closeButton)document.body.removeChild(closeButton)};var setupDefaultCloseHandler=function(){document.body.addEventListener(\"click\",function(e){e=e||window.event;var target=e.target||e.srcElement;if(target.id===closeId)safeClose()})};var contains=function(value,obj){for(var i in obj)if(obj[i]===value)return true;return false};var stringify=function(obj){if(typeof obj==\"object\")if(obj.push){var out=[];for(var p in obj)if(obj.hasOwnProperty(p))out.push(obj[p]);return\"[\"+out.join(\",\")+\"]\"}else{var out=[];for(var p in obj)if(obj.hasOwnProperty(p))out.push(\"'\"+p+\"':\"+obj[p]);return\"{\"+out.join(\",\")+\"}\"}else return new String(obj)};var broadcastEvent=function(){var args=new Array(arguments.length);for(var i=0;i<arguments.length;i++)args[i]=arguments[i];var event=args.shift();try{if(listeners[event])for(var j=0;j<listeners[event].length;j++)if(typeof listeners[event][j]===\"function\")listeners[event][j].apply(undefined,args);else if(typeof listeners[event][j]===\"string\"&&typeof window[listeners[event][j]]===\"function\")window[listeners[event][j]].apply(undefined,args)}catch(e){console.log(e)}};mraid.disable=function(){removeDefaultClose();disable=true};mraid.addEventListener=function(event,listener){if(disable)return;if(!event||!listener)broadcastEvent(EVENTS.ERROR,\"Both event and listener are required.\",\"addEventListener\");else if(!contains(event,EVENTS))broadcastEvent(EVENTS.ERROR,\"Unknown event: \"+event,\"addEventListener\");else if(!listeners[event])listeners[event]=[listener];else listeners[event].push(listener);flurryBridge.executeCall(\"eventListenerAdded\")};mraid.stateChange=function(newState){if(disable)return;if(currentState===newState)return;broadcastEvent(EVENTS.INFO,\"setting state to \"+stringify(newState));var oldState=currentState;currentState=newState;if(oldState===STATES.LOADING&&newState===STATES.DEFAULT){setupDefaultCloseHandler();updateDefaultClose();broadcastEvent(EVENTS.READY)}else if(oldState===STATES.HIDDEN||newState===STATES.HIDDEN)broadcastEvent(EVENTS.VIEWABLECHANGE);else if(oldState===STATES.DEFAULT&&newState===STATES.EXPANDED)updateDefaultClose();else if(newState===STATES.DEFAULT&&oldState===STATES.EXPANDED)updateDefaultClose();broadcastEvent(EVENTS.STATECHANGE,currentState)};mraid.close=function(){if(disable)return;var state=mraid.getState();if(state===STATES.DEFAULT){mraid.stateChange(STATES.HIDDEN);flurryBridge.executeCall(\"adWillClose\")}else if(state===STATES.EXPANDED){mraid.stateChange(STATES.DEFAULT);flurryBridge.executeCall(\"collapse\")}else console.log(\"close() called in state \"+state)};mraid.expand=function(url){if(disable)return;var state=mraid.getState();if(state!==STATES.DEFAULT){console.log(\"expand() called in state \"+state);return}if(placementType===\"interstitial\"){console.log(\"expand() called for placement type \"+placementType);return}if(url)flurryBridge.executeCall(\"expand\",\"width\",expandProperties.width,\"height\",expandProperties.height,\"url\",url);else flurryBridge.executeCall(\"expand\",\"width\",expandProperties.width,\"height\",expandProperties.height);mraid.stateChange(STATES.EXPANDED)};mraid.setExpandProperties=function(properties){if(disable)return;if(typeof properties.width===\"number\"&&!isNaN(properties.width))expandProperties.width=properties.width;if(typeof properties.height===\"number\"&&!isNaN(properties.height))expandProperties.height=properties.height;if(typeof properties.useCustomClose===\"boolean\"){expandProperties.useCustomClose=properties.useCustomClose;updateDefaultClose()}};mraid.getExpandProperties=function(properties){if(disable)return;var ret={};ret.width=expandProperties.width;ret.height=expandProperties.height;ret.isModal=expandProperties.isModal;ret.useCustomClose=expandProperties.useCustomClose;return ret};mraid.getPlacementType=function(){return placementType};mraid.getVersion=function(){if(disable)return\"\";return\"1.0\"};mraid.getState=function(){if(disable)return\"\";return currentState};mraid.isViewable=function(){if(disable)return false;if(mraid.getState()===\"hidden\")return false;else return true};mraid.open=function(url){if(disable)return;try{flurryBridge.executeCall(\"open\",\"url\",url)}catch(e){console.log(e)}};mraid.removeEventListener=function(event,listener){if(disable)return;if(!event)broadcastEvent(\"error\",\"Must specify an event.\",\"removeEventListener\");else if(listener&&listeners[event])for(var i=0;i<listeners[event].length;i++){if(listeners[event][i]===listener)listeners[event].splice(i,1)}else if(listeners[event])listeners[event]=[]};mraid.useCustomClose=function(use){if(disable)return;if(typeof use===\"boolean\"){expandProperties.useCustomClose=use;updateDefaultClose()}};return mraid};");
            sb.append("window.flurryAdapterAvailable=true;if(typeof window.FlurryAdapterReady === 'function'){window.FlurryAdapterReady();}window.mraid=mraidCtor(window.flurryadapter," + str + ");");
        }
        sb.append("})();");
        if (bnVar.du != null) {
            bnVar.du.loadUrl(sb.toString());
        }
        bnVar.dv = true;
    }

    static boolean d(bn bnVar) {
        return bnVar.dE;
    }

    static boolean e(bn bnVar) {
        return bnVar.dD;
    }

    static void f(bn bnVar) {
        if (bnVar.ag()) {
            ax.a(bnVar.dK, ax.I(), true);
        }
    }

    static void g(bn bnVar) {
        bnVar.dv = false;
    }

    static void h(bn bnVar) {
        StringBuilder sb = new StringBuilder();
        sb.append("javascript:");
        String string = bnVar.ah().getContent().toString();
        if (!bnVar.dH && string != null && string.length() > 0 && !string.equals("{}")) {
            sb.append("(function(){");
            sb.append("if(!window.Hogan){var Hogan={};(function(Hogan,useArrayBuffer){Hogan.Template=function(renderFunc,text,compiler,options){this.r=renderFunc||this.r;this.c=compiler;this.options=options;this.text=text||\"\";this.buf=useArrayBuffer?[]:\"\"};Hogan.Template.prototype={r:function(context,partials,indent){return\"\"},v:hoganEscape,t:coerceToString,render:function render(context,partials,indent){return this.ri([context],partials||{},indent)},ri:function(context,partials,indent){return this.r(context,partials,indent)},rp:function(name,context,partials,indent){var partial=partials[name];if(!partial)return\"\";if(this.c&&typeof partial==\"string\")partial=this.c.compile(partial,this.options);return partial.ri(context,partials,indent)},rs:function(context,partials,section){var tail=context[context.length-1];if(!isArray(tail)){section(context,partials,this);return}for(var i=0;i<tail.length;i++){context.push(tail[i]);section(context,partials,this);context.pop()}},s:function(val,ctx,partials,inverted,start,end,tags){var pass;if(isArray(val)&&val.length===0)return false;if(typeof val==\"function\")val=this.ls(val,ctx,partials,inverted,start,end,tags);pass=val===\"\"||!!val;if(!inverted&&pass&&ctx)ctx.push(typeof val==\"object\"?val:ctx[ctx.length-1]);return pass},d:function(key,ctx,partials,returnFound){var names=key.split(\".\"),val=this.f(names[0],ctx,partials,returnFound),cx=null;if(key===\".\"&&isArray(ctx[ctx.length-2]))return ctx[ctx.length-1];for(var i=1;i<names.length;i++)if(val&&typeof val==\"object\"&&names[i]in val){cx=val;val=val[names[i]]}else val=\"\";if(returnFound&&!val)return false;if(!returnFound&&typeof val==\"function\"){ctx.push(cx);val=this.lv(val,ctx,partials);ctx.pop()}return val},f:function(key,ctx,partials,returnFound){var val=false,v=null,found=false;for(var i=ctx.length-1;i>=0;i--){v=ctx[i];if(v&&typeof v==\"object\"&&key in v){val=v[key];found=true;break}}if(!found)return returnFound?false:\"\";if(!returnFound&&typeof val==\"function\")val=this.lv(val,ctx,partials);return val},ho:function(val,cx,partials,text,tags){var compiler=this.c;var options=this.options;options.delimiters=tags;var t=val.call(cx,text,function(t){return compiler.compile(t,options).render(cx,partials)});this.b(compiler.compile(t.toString(),options).render(cx,partials));return false},b:useArrayBuffer?function(s){this.buf.push(s)}:function(s){this.buf+=s},fl:useArrayBuffer?function(){var r=this.buf.join(\"\");this.buf=[];return r}:function(){var r=this.buf;this.buf=\"\";return r},ls:function(val,ctx,partials,inverted,start,end,tags){var cx=ctx[ctx.length-1],t=null;if(!inverted&&this.c&&val.length>0)return this.ho(val,cx,partials,this.text.substring(start,end),tags);t=val.call(cx);if(typeof t==\"function\")if(inverted)return true;else if(this.c)return this.ho(t,cx,partials,this.text.substring(start,end),tags);return t},lv:function(val,ctx,partials){var cx=ctx[ctx.length-1];var result=val.call(cx);if(typeof result==\"function\")result=result.call(cx);result=coerceToString(result);if(this.c&&~result.indexOf(\"{{\"))return this.c.compile(result,this.options).render(cx,partials);return result}};var rAmp=/&/g,rLt=/</g,rGt=/>/g,rApos=/\\'/g,rQuot=/\\\"/g,hChars=/[&<>\\\"\\']/;function coerceToString(val){return String(val===null||val===undefined?\"\":val)}function hoganEscape(str){str=coerceToString(str);return hChars.test(str)?str.replace(rAmp,\"&amp;\").replace(rLt,\"&lt;\").replace(rGt,\"&gt;\").replace(rApos,\"&#39;\").replace(rQuot,\"&quot;\"):str}var isArray=Array.isArray||function(a){return Object.prototype.toString.call(a)===\"[object Array]\"}})(typeof exports!==\"undefined\"?exports:Hogan);(function(Hogan){var rIsWhitespace=/\\S/,rQuot=/\\\"/g,rNewline=/\\n/g,rCr=/\\r/g,rSlash=/\\\\/g,tagTypes={\"#\":1,\"^\":2,\"/\":3,\"!\":4,\">\":5,\"<\":6,\"=\":7,\"_v\":8,\"{\":9,\"&\":10};Hogan.scan=function scan(text,delimiters){var len=text.length,IN_TEXT=0,IN_TAG_TYPE=1,IN_TAG=2,state=IN_TEXT,tagType=null,tag=null,buf=\"\",tokens=[],seenTag=false,i=0,lineStart=0,otag=\"{{\",ctag=\"}}\";function addBuf(){if(buf.length>0){tokens.push(new String(buf));buf=\"\"}}function lineIsWhitespace(){var isAllWhitespace=true;for(var j=lineStart;j<tokens.length;j++){isAllWhitespace=tokens[j].tag&&tagTypes[tokens[j].tag]<tagTypes[\"_v\"]||!tokens[j].tag&&tokens[j].match(rIsWhitespace)===null;if(!isAllWhitespace)return false}return isAllWhitespace}function filterLine(haveSeenTag,noNewLine){addBuf();if(haveSeenTag&&lineIsWhitespace())for(var j=lineStart,next;j<tokens.length;j++){if(!tokens[j].tag){if((next=tokens[j+1])&&next.tag==\">\")next.indent=tokens[j].toString();tokens.splice(j,1)}}else if(!noNewLine)tokens.push({tag:\"\\n\"});seenTag=false;lineStart=tokens.length}function changeDelimiters(text,index){var close=\"=\"+ctag,closeIndex=text.indexOf(close,index),delimiters=trim(text.substring(text.indexOf(\"=\",index)+1,closeIndex)).split(\" \");otag=delimiters[0];ctag=delimiters[1];return closeIndex+close.length-1}if(delimiters){delimiters=delimiters.split(\" \");otag=delimiters[0];ctag=delimiters[1]}for(i=0;i<len;i++)if(state==IN_TEXT)if(tagChange(otag,text,i)){--i;addBuf();state=IN_TAG_TYPE}else if(text.charAt(i)==\"\\n\")filterLine(seenTag);else buf+=text.charAt(i);else if(state==IN_TAG_TYPE){i+=otag.length-1;tag=tagTypes[text.charAt(i+1)];tagType=tag?text.charAt(i+1):\"_v\";if(tagType==\"=\"){i=changeDelimiters(text,i);state=IN_TEXT}else{if(tag)i++;state=IN_TAG}seenTag=i}else if(tagChange(ctag,text,i)){tokens.push({tag:tagType,n:trim(buf),otag:otag,ctag:ctag,i:tagType==\"/\"?seenTag-ctag.length:i+otag.length});buf=\"\";i+=ctag.length-1;state=IN_TEXT;if(tagType==\"{\")if(ctag==\"}}\")i++;else cleanTripleStache(tokens[tokens.length-1])}else buf+=text.charAt(i);filterLine(seenTag,true);return tokens};function cleanTripleStache(token){if(token.n.substr(token.n.length-1)===\"}\")token.n=token.n.substring(0,token.n.length-1)}function trim(s){if(s.trim)return s.trim();return s.replace(/^\\s*|\\s*$/g,\"\")}function tagChange(tag,text,index){if(text.charAt(index)!=tag.charAt(0))return false;for(var i=1,l=tag.length;i<l;i++)if(text.charAt(index+i)!=tag.charAt(i))return false;return true}function buildTree(tokens,kind,stack,customTags){var instructions=[],opener=null,token=null;while(tokens.length>0){token=tokens.shift();if(token.tag==\"#\"||token.tag==\"^\"||isOpener(token,customTags)){stack.push(token);token.nodes=buildTree(tokens,token.tag,stack,customTags);instructions.push(token)}else if(token.tag==\"/\"){if(stack.length===0)throw new Error(\"Closing tag without opener: /\"+token.n);opener=stack.pop();if(token.n!=opener.n&&!isCloser(token.n,opener.n,customTags))throw new Error(\"Nesting error: \"+opener.n+\" vs. \"+token.n);opener.end=token.i;return instructions}else instructions.push(token)}if(stack.length>0)throw new Error(\"missing closing tag: \"+stack.pop().n);return instructions}function isOpener(token,tags){for(var i=0,l=tags.length;i<l;i++)if(tags[i].o==token.n){token.tag=\"#\";return true}}function isCloser(close,open,tags){for(var i=0,l=tags.length;i<l;i++)if(tags[i].c==close&&tags[i].o==open)return true}function writeCode(tree){return'var _=this;_.b(i=i||\"\");'+walk(tree)+\"return _.fl();\"}Hogan.generate=function(code,text,options){if(options.asString)return\"function(c,p,i){\"+code+\";}\";return new Hogan.Template(new Function(\"c\",\"p\",\"i\",code),text,Hogan,options)};function esc(s){return s.replace(rSlash,\"\\\\\\\\\").replace(rQuot,'\\\\\"').replace(rNewline,\"\\\\n\").replace(rCr,\"\\\\r\")}function chooseMethod(s){return~s.indexOf(\".\")?\"d\":\"f\"}function walk(tree){var code=\"\";for(var i=0,l=tree.length;i<l;i++){var tag=tree[i].tag;if(tag==\"#\")code+=section(tree[i].nodes,tree[i].n,chooseMethod(tree[i].n),tree[i].i,tree[i].end,tree[i].otag+\" \"+tree[i].ctag);else if(tag==\"^\")code+=invertedSection(tree[i].nodes,tree[i].n,chooseMethod(tree[i].n));else if(tag==\"<\"||tag==\">\")code+=partial(tree[i]);else if(tag==\"{\"||tag==\"&\")code+=tripleStache(tree[i].n,chooseMethod(tree[i].n));else if(tag==\"\\n\")code+=text('\"\\\\n\"'+(tree.length-1==i?\"\":\" + i\"));else if(tag==\"_v\")code+=variable(tree[i].n,chooseMethod(tree[i].n));else if(tag===undefined)code+=text('\"'+esc(tree[i])+'\"')}return code}function section(nodes,id,method,start,end,tags){return\"if(_.s(_.\"+method+'(\"'+esc(id)+'\",c,p,1),'+\"c,p,0,\"+start+\",\"+end+',\"'+tags+'\")){'+\"_.rs(c,p,\"+\"function(c,p,_){\"+walk(nodes)+\"});c.pop();}\"}function invertedSection(nodes,id,method){return\"if(!_.s(_.\"+method+'(\"'+esc(id)+'\",c,p,1),c,p,1,0,0,\"\")){'+walk(nodes)+\"};\"}function partial(tok){return'_.b(_.rp(\"'+esc(tok.n)+'\",c,p,\"'+(tok.indent||\"\")+'\"));'}function tripleStache(id,method){return\"_.b(_.t(_.\"+method+'(\"'+esc(id)+'\",c,p,0)));'}function variable(id,method){return\"_.b(_.v(_.\"+method+'(\"'+esc(id)+'\",c,p,0)));'}function text(id){return\"_.b(\"+id+\");\"}Hogan.parse=function(tokens,text,options){options=options||{};return buildTree(tokens,\"\",[],options.sectionTags||[])},Hogan.cache={};Hogan.compile=function(text,options){options=options||{};var key=text+\"||\"+!!options.asString;var t=this.cache[key];if(t)return t;t=this.generate(writeCode(this.parse(this.scan(text,options.delimiters),text,options)),text,options);return this.cache[key]=t}})(typeof exports!==\"undefined\"?exports:Hogan);window.Hogan=Hogan;}");
            sb.append("if(!window.flurryadapter){var flurryBridgeCtor=function(w){var flurryadapter={};flurryadapter.flurryCallQueue=[];flurryadapter.flurryCallInProgress=false;flurryadapter.callComplete=function(cmd){if(this.flurryCallQueue.length==0){this.flurryCallInProgress=false;return}var adapterCall=this.flurryCallQueue.splice(0,1)[0];this.executeNativeCall(adapterCall);return\"OK\"};flurryadapter.executeCall=function(command){var adapterCall=\"flurry://flurrycall?event=\"+command;var value;for(var i=1;i<arguments.length;i+=2){value=arguments[i+1];if(value==null)continue;adapterCall+=\"&\"+arguments[i]+\"=\"+escape(value)}if(this.flurryCallInProgress)this.flurryCallQueue.push(adapterCall);else this.executeNativeCall(adapterCall)};flurryadapter.executeNativeCall=function(adapterCall){if(adapterCall.length==0)return;this.flurryCallInProgress=true;w.location=adapterCall};return flurryadapter};window.flurryadapter=flurryBridgeCtor(window);}");
            sb.append("if(!window.flurryAdapterAvailable){window.flurryAdapterAvailable=true;if(typeof window.FlurryAdapterReady === 'function'){window.FlurryAdapterReady();} }");
            String strS = bd.s(string);
            sb.append("var content='");
            sb.append(strS);
            sb.append("';var compiled=window.Hogan.compile(document.body.innerHTML);var rendered=compiled.render(JSON.parse(content));document.body.innerHTML=rendered;");
            sb.append("if(window.mraid){window.mraid.useCustomClose(true);}");
            sb.append("})();");
        }
        sb.append("if(window.mraid){window.mraid.stateChange(window.mraid.STATES.DEFAULT);}");
        if (bnVar.du != null) {
            bnVar.du.loadUrl(sb.toString());
        }
    }

    static List i(bn bnVar) {
        return bnVar.dM;
    }

    static Context j(bn bnVar) {
        return bnVar.J;
    }

    static Activity k(bn bnVar) {
        return bnVar.dK;
    }

    static View l(bn bnVar) {
        return bnVar.dh;
    }

    static WebChromeClient m(bn bnVar) {
        return bnVar.dx;
    }

    static FrameLayout n(bn bnVar) {
        return bnVar.dk;
    }

    static Dialog o(bn bnVar) {
        return bnVar.dz;
    }

    static Dialog p(bn bnVar) {
        return bnVar.dB;
    }

    static int q(bn bnVar) {
        return bnVar.di;
    }

    static WebChromeClient.CustomViewCallback r(bn bnVar) {
        return bnVar.dy;
    }

    static ce s(bn bnVar) {
        return bnVar.dt;
    }

    bn(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, int i) {
        super(context, flurryAds, czVar);
        this.d = getClass().getSimpleName();
        this.dL = null;
        this.J = context;
        if (context instanceof Activity) {
            this.dK = (Activity) context;
        }
        setClickable(true);
        this.M = adUnit;
        this.N = i;
        this.L = czVar;
        if (this.M != null) {
            this.dG = this.M.getAdFrames();
            this.dH = this.M.getCombinable().intValue() == 1;
            if (this.dH) {
                this.dJ = new HashMap();
                this.dI = new HashMap();
                this.dJ.put(czVar.at(), czVar);
                this.dI.put(adUnit.getAdFrames().get(0).getAdGuid().toString(), adUnit);
            }
            this.Q = flurryAds;
            this.cJ = this.Q.cJ;
            this.M = this.M;
            this.L = this.L;
            this.dM = new LinkedList();
        }
    }

    private void ac() {
        if (ag()) {
            try {
                ((Activity) this.J).finish();
            } catch (ClassCastException e) {
                String str = "caught class cast exception: " + e;
            }
        }
    }

    @Override
    public final void initLayout(Context context) {
        String str = "initLayout: ad creative layout: {width = " + ah().getAdSpaceLayout().getAdWidth() + ", height = " + ah().getAdSpaceLayout().getAdHeight() + "}";
        removeAllViews();
        setFocusable(true);
        setFocusableInTouchMode(true);
        switch (ad()) {
            case 1:
            case 2:
                if (this.du == null) {
                    this.du = new WebView(context);
                    this.du.getSettings().setJavaScriptEnabled(true);
                    this.du.setVerticalScrollBarEnabled(false);
                    this.du.setHorizontalScrollBarEnabled(false);
                    this.du.setBackgroundColor(0);
                    this.du.clearCache(false);
                    this.dx = new cs(this);
                    this.du.setWebChromeClient(this.dx);
                    this.dw = new bz(this);
                    this.du.setWebViewClient(this.dw);
                }
                a("rendered", Collections.emptyMap(), this.M, this.L, this.N, 0);
                if (ad() == 1) {
                    if (this.dL != null) {
                        this.du.loadUrl(this.dL);
                    } else {
                        this.du.loadUrl(ae());
                    }
                } else if (ad() == 2) {
                    this.du.loadDataWithBaseURL("base://url/", ae(), "text/html", "utf-8", "base://url/");
                }
                this.du.setLayoutParams(new RelativeLayout.LayoutParams(-1, -1));
                break;
            case 3:
                if (this.dt == null) {
                    this.dt = new ce(context);
                    this.dt.setOnPreparedListener(this);
                    this.dt.setOnCompletionListener(this);
                    this.dt.setOnErrorListener(this);
                    this.dt.setMediaController(new MediaController(context));
                }
                this.dt.setVideoURI(Uri.parse(ae()));
                db.c(this.d, "URI: " + Uri.parse(ae()).toString());
                this.dt.setLayoutParams(new RelativeLayout.LayoutParams(-1, -1));
                addView(this.dt);
                ((RelativeLayout) this.dt.getParent()).setGravity(17);
                this.B = new ProgressDialog(context);
                this.B.setProgressStyle(0);
                this.B.setMessage("Loading...");
                this.B.setCancelable(true);
                this.B.setOnKeyListener(this);
                this.B.show();
                break;
            default:
                a("renderFailed", Collections.emptyMap(), this.M, this.L, this.N, 0);
                break;
        }
    }

    @Override
    public final void performAction$3deb3ec3(af afVar, FlurryAds flurryAds, int i) {
        int i2;
        int iL;
        int iM;
        String str;
        String str2;
        String str3;
        String str4 = afVar.bu;
        cw cwVar = afVar.bw;
        Map<String, String> map = afVar.bv;
        if (i > 10) {
            String str5 = "Maximum depth for event/action loop exceeded when performing action:" + str4 + "," + map + ",triggered by:" + cwVar.eW;
            return;
        }
        String str6 = "performAction(action=" + str4 + ",params=" + afVar.bv + ",triggering event=" + cwVar.eW + ")";
        if (str4.equals("nextAdUnit")) {
            try {
                ac acVar = (ac) getParent();
                if (acVar != null) {
                    try {
                        i2 = Integer.parseInt(afVar.bv.get("delay"));
                    } catch (NumberFormatException e) {
                        i2 = 0;
                    }
                    acVar.a(i2 * 1000);
                }
            } catch (ClassCastException e2) {
                e2.toString();
                ac();
                if (!ag()) {
                    try {
                        this.Q.d(this.J, this.M.getAdSpace().toString());
                    } catch (Exception e3) {
                        String str7 = "remove ad exception: " + e3;
                    }
                }
            }
        } else if (str4.equals("nextFrame")) {
            int i3 = this.N + 1;
            String str8 = map.get("offset");
            if (str8 != null) {
                if (str8.equals("next")) {
                    i3 = this.N + 1;
                } else if (!str8.equals("current")) {
                    try {
                        i3 = Integer.parseInt(str8);
                    } catch (NumberFormatException e4) {
                        String str9 = "caught: " + e4.getMessage();
                    }
                } else {
                    return;
                }
            }
            a("clicked", Collections.emptyMap());
            if (this.dH) {
                String str10 = afVar.bw.bv.get("guid");
                if (str10 != null) {
                    this.M = v(str10);
                    this.dG = this.M.getAdFrames();
                    this.L = afVar.bw.L;
                    if (ag()) {
                        this.Q.a(this.M);
                        this.Q.b(this.L);
                    }
                    this.N = i3;
                    this.dH = false;
                    initLayout(this.J);
                }
            } else if (i3 != this.N && i3 < this.dG.size()) {
                AdFrame adFrame = this.M.getAdFrames().get(i3);
                String strAf = af();
                String string = adFrame.getAdSpaceLayout().getFormat().toString();
                if (string.equals(strAf)) {
                    this.N = i3;
                    initLayout(this.J);
                } else if (string.equals("takeover")) {
                    this.Q.b(this.L);
                    this.Q.a(this.M);
                    Intent intent = new Intent(this.J, FlurryFullscreenTakeoverActivity.class);
                    intent.putExtra("frameIndex", i3);
                    this.Q.a(this.J, intent, this.M.getAdSpace().toString());
                }
            }
        } else if (str4.equals("closeAd")) {
            ac();
        } else if (str4.equals("notifyUser")) {
            AlertDialog.Builder builder = new AlertDialog.Builder(this.J);
            if (map.containsKey("message") && map.containsKey("confirmDisplay") && map.containsKey("cancelDisplay")) {
                str = map.get("message");
                str2 = map.get("confirmDisplay");
                str3 = map.get("cancelDisplay");
            } else {
                str = "Are you sure?";
                str2 = "Cancel";
                str3 = "OK";
            }
            builder.setMessage(str).setCancelable(false).setPositiveButton(str3, new bx(this, cwVar, i)).setNegativeButton(str2, new bt(this, cwVar, i));
            this.dF = builder.create();
            if (this.dt != null && ad() == 3) {
                this.dt.pause();
            }
            this.dF.show();
        } else if (str4.equals("loadAdComponents")) {
            int i4 = 1;
            int i5 = 3;
            if (map.containsKey("min") && map.containsKey("max")) {
                try {
                    i4 = Integer.parseInt(map.get("min"));
                    i5 = Integer.parseInt(map.get("max"));
                } catch (NumberFormatException e5) {
                    i4 = 1;
                    i5 = 3;
                }
            }
            this.M.getAdSpace().toString();
            List<AdUnit> listB = b(i4, i5);
            if (listB.size() > 0) {
                this.M.getAdSpace().toString();
                String strF = f(listB);
                if (this.du != null) {
                    this.du.loadUrl("javascript:(function() {var multiadwraps=document.getElementsByClassName('multiAdWrap');if(multiadwraps.length>0){var template=document.getElementsByClassName('multiAdWrap')[0];var compiled=Hogan.compile(template.innerHTML);template.innerHTML='';template.innerHTML=compiled.render(JSON.parse(" + strF + "));}})();");
                    this.du.loadUrl("javascript:flurryadapter.callComplete();");
                }
                for (AdUnit adUnit : listB) {
                    HashMap map2 = new HashMap();
                    map2.put("guid", adUnit.getAdFrames().get(0).getAdGuid().toString());
                    a("rendered", map2, adUnit, u(adUnit.getAdFrames().get(0).getAdGuid().toString()), 0, 0);
                }
                if (this.du != null && !a(this.du)) {
                    addView(this.du);
                }
            } else {
                a("renderFailed", Collections.emptyMap(), this.M, this.L, this.N, 0);
            }
        } else if (str4.equals("doExpand")) {
            int iL2 = bd.l(this.J);
            int iM2 = bd.m(this.J);
            if (afVar.bw.bv.containsKey("width") && afVar.bw.bv.containsKey("height")) {
                try {
                    iL = bd.b(this.J, Integer.parseInt(afVar.bw.bv.get("width")));
                    iM = bd.b(this.J, Integer.parseInt(afVar.bw.bv.get("height")));
                } catch (NumberFormatException e6) {
                    e6.getMessage();
                    iL = bd.l(this.J);
                    iM = bd.m(this.J);
                }
            } else {
                iL = iL2;
                iM = iM2;
            }
            String str11 = "expand to width = " + iL + " height = " + iM;
            try {
                if (((ac) getParent()) != null) {
                    a("clicked", Collections.emptyMap());
                    if (this.dB == null) {
                        String str12 = "expand(" + iL + "," + iM + ")";
                        if (this.du != null && -1 != indexOfChild(this.du)) {
                            removeView(this.du);
                        }
                        this.dA = this.dK.getRequestedOrientation();
                        if (this.dC == null) {
                            this.dC = new FrameLayout(this.J);
                            this.dC.setBackgroundColor(-16777216);
                            if (this.du != null && this.du.getParent() == null) {
                                this.dC.addView(this.du, new FrameLayout.LayoutParams(-1, -1, 17));
                            }
                        }
                        if (this.dB == null) {
                            this.dB = new Dialog(this.J, 16973834);
                            x.a(this.dB.getWindow());
                            this.dB.setContentView(this.dC, new ViewGroup.LayoutParams(-1, -1));
                            this.dB.setOnDismissListener(new bv(this));
                            this.dB.setCancelable(true);
                            this.dB.show();
                        }
                        ax.a(this.dK, ax.I(), true);
                        this.K.b(this.M.getAdSpace().toString(), false);
                    }
                }
                if (afVar.bw.bv.containsKey("url")) {
                    this.dL = afVar.bw.bv.get("url");
                    initLayout(this.J);
                }
            } catch (ClassCastException e7) {
                e7.getMessage();
            }
        } else if (str4.equals("doCollapse")) {
            int iIntValue = ah().getAdSpaceLayout().getAdWidth().intValue();
            int iIntValue2 = ah().getAdSpaceLayout().getAdHeight().intValue();
            int iB = bd.b(this.J, iIntValue);
            int iB2 = bd.b(this.J, iIntValue2);
            if (this.dL != null) {
                this.dL = null;
                initLayout(this.J);
            }
            try {
                if (((ac) getParent()) != null) {
                    a(iB, iB2);
                }
            } catch (ClassCastException e8) {
                String str13 = "action doCollapse failed:" + e8.getMessage();
            }
        } else {
            if (str4.equals("directOpen")) {
                a("clicked", Collections.emptyMap());
            }
            this.K.performAction$3deb3ec3(afVar, flurryAds, i);
        }
        if (!this.dM.contains(afVar.bw.eW) || this.du == null) {
            return;
        }
        this.du.loadUrl("javascript:flurryadapter.callComplete('" + afVar.bw.eW + "');");
        this.dM.remove(afVar.bw.eW);
    }

    private void a(int i, int i2) {
        if (this.dB != null) {
            String str = "collapse(" + i + "," + i2 + ")";
            if (this.dB != null && this.dB.isShowing()) {
                this.dB.hide();
                this.dB.setOnDismissListener(null);
                this.dB.dismiss();
            }
            this.dB = null;
            ax.a(this.dK, this.dA);
            if (this.dC != null) {
                if (this.du != null && -1 != this.dC.indexOfChild(this.du)) {
                    this.dC.removeView(this.du);
                }
                this.dC = null;
            }
            if (this.du != null && this.du.getParent() == null) {
                addView(this.du);
            }
            this.K.j(this.M.getAdSpace().toString());
        }
    }

    @Override
    public final void onCompletion(MediaPlayer mediaPlayer) {
        a("videoCompleted", Collections.emptyMap(), this.M, this.L, this.N, 0);
    }

    @Override
    public final void onPrepared(MediaPlayer mediaPlayer) {
        if (ad() == 3) {
            if (this.B.isShowing()) {
                this.B.dismiss();
            }
            if (this.dF == null || !this.dF.isShowing()) {
                this.dt.start();
            }
            a("rendered", Collections.emptyMap(), this.M, this.L, this.N, 0);
            a("videoStart", Collections.emptyMap(), this.M, this.L, this.N, 0);
        }
    }

    @Override
    public final boolean onError(MediaPlayer mediaPlayer, int i, int i2) {
        if (this.B != null && this.B.isShowing()) {
            this.B.dismiss();
        }
        a("renderFailed", Collections.emptyMap(), this.M, this.L, this.N, 0);
        removeView(this.dt);
        return false;
    }

    @Override
    public final void stop() {
        if (ad() == 3) {
            if (this.B != null && this.B.isShowing()) {
                this.B.dismiss();
            }
            if (this.dt != null && this.dt.isPlaying()) {
                this.dt.stopPlayback();
            }
        }
        if (this.du != null) {
            if (this.dh != null && this.dx != null) {
                this.dx.onHideCustomView();
            }
            if (this.dB != null) {
                a(0, 0);
            }
            removeView(this.du);
            this.du.stopLoading();
            if (l.SDK_INT >= 11) {
                this.du.onPause();
            }
            this.du.destroy();
            this.du = null;
        }
        if (ag()) {
            a("adClosed", Collections.emptyMap(), this.M, this.L, this.N, 0);
        }
    }

    final void a(String str, Map<String, String> map, AdUnit adUnit, cz czVar, int i, int i2) {
        String str2 = "fireEvent(event=" + str + ",params=" + map + ")";
        this.K.onEvent(new cw(str, map, this.J, adUnit, czVar, i), this, i2);
    }

    final int ad() {
        return ah().getBinding().intValue();
    }

    private String ae() {
        return ah().getDisplay().toString();
    }

    private String af() {
        return ah().getAdSpaceLayout().getFormat().toString();
    }

    final boolean ag() {
        return af().equals("takeover");
    }

    private AdFrame ah() {
        return this.dG.get(this.N);
    }

    private static String f(List<AdUnit> list) {
        StringBuilder sb = new StringBuilder();
        sb.append("'{\"adComponents\":[");
        Iterator<AdUnit> it = list.iterator();
        while (it.hasNext()) {
            sb.append(bd.s(it.next().getAdFrames().get(0).getContent().toString()));
            if (it.hasNext()) {
                sb.append(",");
            }
        }
        sb.append("]}'");
        return sb.toString();
    }

    private List<AdUnit> b(int i, int i2) {
        List<AdUnit> listB = this.cJ.b(this.M.getAdSpace().toString(), i2);
        for (AdUnit adUnit : listB) {
            if (adUnit.getAdFrames().size() > 0) {
                this.dI.put(adUnit.getAdFrames().get(0).getAdGuid().toString(), adUnit);
            }
        }
        return listB;
    }

    private cz u(String str) {
        if (this.dJ == null) {
            return null;
        }
        cz czVar = this.dJ.get(str);
        if (czVar == null) {
            cz czVarA = cx.a(this.Q, str);
            this.dJ.put(str, czVarA);
            return czVarA;
        }
        return czVar;
    }

    private AdUnit v(String str) {
        if (this.dI == null) {
            return null;
        }
        return this.dI.get(str);
    }

    @Override
    final boolean shouldRotate() {
        if (!(this.dB != null)) {
            if (!(this.dz != null)) {
                return true;
            }
        }
        return false;
    }

    final boolean a(View view) {
        ViewParent parent = view.getParent();
        return parent != null && parent == this;
    }

    @Override
    public final boolean onKey(DialogInterface dialogInterface, int i, KeyEvent keyEvent) {
        String str = "onkey,keycode=" + i + ",event=" + keyEvent.getAction();
        if (dialogInterface != this.B || i != 4 || keyEvent.getAction() != 0) {
            return false;
        }
        a("adWillClose", Collections.emptyMap(), this.M, this.L, this.N, 0);
        dialogInterface.dismiss();
        return true;
    }
}
