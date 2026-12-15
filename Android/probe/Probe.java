package app.ahjin.probe;
import android.app.Activity;
import android.os.Bundle;
import android.text.InputType;
import android.view.inputmethod.EditorInfo;
import android.widget.*;
public class Probe extends Activity {
  int count;
  public void onCreate(Bundle b){
    super.onCreate(b);
    LinearLayout root=new LinearLayout(this);root.setOrientation(1);root.setPadding(50,120,50,0);
    TextView label=new TextView(this);label.setTextSize(17);label.setText("Local test • 0 sends");
    root.addView(label, -1,200);
    for(int i=0;i<3;i++){
      EditText edit=new EditText(this);edit.setSingleLine(true);
      edit.setInputType(1|(i==2?InputType.TYPE_TEXT_VARIATION_PASSWORD:0));
      edit.setText(i==0?"hi how are u":i==1?"I am tired and I want to go home":"");
      edit.setHint(i==0?"Send field":i==1?"Rewrite only":"Password");
      edit.setImeOptions(i==1?EditorInfo.IME_ACTION_DONE:EditorInfo.IME_ACTION_SEND);
      edit.setOnEditorActionListener((v,action,event)->{
        if(action!=EditorInfo.IME_ACTION_SEND)return false;
        label.setText("Local test • "+(++count)+" sent • "+v.getText());v.setText("");return true;
      });
      root.addView(edit,-1,180);
    }
    setContentView(root);
  }
}
